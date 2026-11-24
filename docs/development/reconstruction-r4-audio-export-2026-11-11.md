# R4：長時間の音声書き出しと取消し（2026-11-11）

File → Export Audioで、保存先を決めてから別スレッドで指定範囲を書き出す。進捗とCancel Exportをツールバーに表示する。書き出し中も編集画面やTransportは使える。途中取消し・通常終了・書き込み失敗では一時ファイルを破棄し、完了したときだけ保存先を置き換える。

前段は[Band鍵盤・移調・DLSモニター](reconstruction-r4-band-monitor-2026-11-11.md)。受入条件は[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)のR4-03とR7を参照する。

後続のWave strip編集は[TimelineでのWave配置編集](reconstruction-r4-wave-strip-2026-11-11.md)に記録した。以下は長時間書き出し段階での検証結果を保持する。

## 処理と保存の境界

- 保存先を決めた時点のSegmentとProject内の音源を不変のRIFF revisionとして保持する。編集履歴やPCMのコピーは画面スレッドで作らない。外部ファイル参照は、保持した文書のpathを起点に別スレッドで解決する。
- DLS・Waveを解決し、Transportとは別のRenderPlanを構築する。TempoMapで開始／終了tickをframeへ換算し、範囲を一度だけレンダリングする。再生速度、count-in、metronome、repeatは含めない。保存時の音色・Wave配置は通常再生と同じ変換を使う。
- 左右を4,096 framesずつレンダリングし、16-bitステレオPCMを書き足す。出力全体のメモリ確保は行わない。書き出しの上限は[RIFFの32-bitサイズfield](https://learn.microsoft.com/en-us/windows/win32/xaudio2/resource-interchange-file-format--riff-)で決まる。入力RIFFの64 MiB制限は維持する。
- 通常の文書保存と共通の一時ファイルを保存先と同じフォルダに作る。全データをflush・closeした後に取消しを最後に確認し、確定したらrenameする。取消しが先に受理された場合は既存の出力を変更しない。出力先が保存済みの入力文書と同一なら、hard linkを含め拒否する。

旧Windowsの[FileOutput録音](../../legacy/windows/docs/analysis/q3-file-output-stop-2026-10-07.md)は実際の演奏経路から取得する機能（L）。ここでは指定範囲のオフライン書き出しを実装した（I）。AudioPath上の録音・send・複数経路は別途R6で扱う。

## 検証

Apple M1 Pro、macOS 15.6.1。Debug／Release CTest各**62件成功**、JUCEなしASan＋UBSan **61件成功**、音声オフライン22件。TSanは`wave_export_snapshot`と`transport_publication`の2件が成功。

| ケース | 確認 |
| --- | --- |
| `wave_export` | 36,000 framesの範囲を連続レンダリングと左右全サンプルで照合。逆転範囲・repeat・RIFF上限超過を拒否 |
| `wave_export_cancel` | PCMの途中で取消し、flush後での公開拒否、保存先がディレクトリの場合の失敗。元の出力を保持し、存在しなかった出力や一時ファイルを残さない |
| `wave_export_snapshot` | Segmentから配置を削除しWaveを無音にした後でも、取得済みrevisionから別スレッドで元の音声を出力。入力と同一のhard linkを変更しない |

Releaseの別起動で、検証Projectの0〜614,400 ticksを400秒のWAVとして出力した。**19,200,000 frames、48 kHz、76,800,044 bytes**。先頭2秒は前段のDLS＋Wave出力と全bytes一致。途中3箇所は無音、399秒からの末尾1秒は左右96,000 sampleを独立したpan・volumeの計算と照合し、最大int16差1。2秒と400秒のプロセス最大RSSは約118 MiBと117 MiBで、今回の素材では出力サイズに応じた増加は観測されなかった。

Debugの実画面では、64音を含む1,000秒範囲を指定して書き出しを開始。進捗が更新される間にTimelineのZoomとPrimary再生を実行し、Cancel Exportで取り消した。取消し後も再生と実Core Audio callbackが続き、取消し先のWAVと一時ファイルはなかった。続けて0〜3,072 ticksの書き出しが成功し、96,000 framesのWAVを独立読取した。別の実行中にCommand+Qで通常終了し、未確定の出力や一時ファイルを残さなかった。作業コピーのProject・子文書のSHA-256は操作前後で一致した。

ログ・作業コピー・出力・照合結果は`local/evidence/r4-audio-export/`（Git対象外）。`native-long-audit.json`、`native-gui-audit.json`を参照。Core Audioの観測は録音・聴取やdriverの欠落検査を含まない。

## 残る範囲

出力は通常のRIFF WAV、最大約4 GiB。RF64や圧縮形式、大きなWAVをアプリで再読込する機能は追加していない。音源のPCMとRenderPlanはメモリに保持する。長い出力を順に書く方式であり、長いソースを順に読みながら再生する機能とは別である。取消しは準備の工程間と各PCMブロックの後に確認する。参照の読込、プラン構築、flush自体は途中で強制停止しない。

次はWaveの残る編集操作と、R3 secondary／Transition、R2の操作回帰、Style所有・和声へ進む。R0の実音確認とR5〜R7の受入は継続中。
