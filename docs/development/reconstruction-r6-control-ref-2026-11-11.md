# R6-01 Control Secondary の共有テンポ

Timeline の SegmentRef で Role に `Control Secondary` を選ぶ。ネイティブ Play Flags `0x280` に保存し、指定した境界で子 Segment を起動する。子の Tempo Track は再生中の Primary と同時に鳴っている Secondary の音楽時刻を進める。Transport の Current Tempo と状態欄に適用中のテンポと役割を表示する。

## 再現仕様

- **D／L**。DirectMusic の Play Multi サンプルでは、Tempo Track を持つ Control Secondary が Primary のテンポを変更する。SDK は、Control Secondary にテンポがない場合の取得元を Primary とする。旧 Windows 再構築版の試験は `0x280` の子の発音を検査する。[Play Multi Sample](https://documentation.help/DirectMusic/playmultisample.htm)・[Control Segments](https://documentation.help/DirectMusic/controlsegments.htm)・[旧 Windows の Segment Trigger 試験](../../legacy/windows/tests/producer/segment_trigger_tests.h)
- **I**。子の Start を起点に Tempo Track を読み、途中のテンポ変更と子のループを反映する。制御トラックを持つ最新の Control Secondary を使い、その子の終了後は再生中の前の Control Secondary または Primary のテンポへ戻る。子に適用できる Tempo イベントがまだなければ、その間のテンポは Primary から取得する。普通の Secondary が共有テンポを継続利用する範囲は、Control Secondary が有効な区間である。Primary の callback から手動起動済み Secondary にもその区間のテンポをサンプル位置付きで渡す。
- **D／I**。音楽時刻のノート、コントローラ、Marker、Lyric、Wave の開始・終了を共有テンポで進める。実時間で配置した Wave の開始・終了と PCM の読出しは音声サンプルの時計を使う。編集中の再生計画を採用する場合やカーソルから演奏を開始する場合は、指定の音楽位置を起点に制御状態を再構成する。[Clock Time and Music Time](https://documentation.help/DirectMusic/clocktimeandmusictime.htm)・[Wave Item Header](https://documentation.help/DirectMusic/dmusiowaveitemheader.htm)
- **I**。WAV は選択した元 Segment の tick 範囲を、共有テンポを通過した後の実フレーム数で保存する。範囲開始前に起動する参照も演奏順に処理する。書き出したフレーム数で一時ファイルの WAV ヘッダーを更新してから保存先を置き換える。Primary が参照先に置き換わった後は、既存の Primary 切替書き出しと同じく、元 Segment の残りの範囲を切替位置からの経過フレームで数える。

共有 Chord、Command、Mute、拍子のフォールバック、手動スロットからメインの演奏へ制御を渡す経路、Control Secondary の外での連続した時計共有は継続作業。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各101件と core ASan／UBSan 100件が成功した。`transport_control_ref` で Tempo Track の途中変更、テンポのない子のフォールバック、重なった制御の優先順、ループ、カーソル再生、Panic を照合した。試験用 MIDI sink の発音フレーム、音楽時刻・実時間の Wave、手動 Secondary の終了フレームを検査し、callback でメモリ確保・解放がないことを確認した。`segment_ref` で範囲 WAV の照合と取消し時の保全を検査した。
- Release GUI で `Shared Tempo Arrangement` の第3拍に `Tempo Cue` を Control Secondary として配置し、Project を保存した。別プロセスで再演奏し、Primary の表示名を保ったまま 120 → 60 → 240 → 120 BPM に変わることを確認した。独立した RIFF 解析で、時刻1536 tick、Play Flags `0x280`、参照先の GUID と相対ファイル名を確認した。
- 保存後と再読込後の Core Audio callback で、テンポの各区間での親子の発音と復帰後の Primary の継続を照合した。各回の DLS 発音は204,000フレームで、起動数超過は0件だった。GUI で書き出した48 kHz／16-bit stereo WAV の全204,000フレームは、元 DLS PCM からの独立計算と一致した。別プロセスで書き出した範囲の48,000フレームは全体の同区間と一致した。Project と3文書の SHA-256 は再演奏と書き出し後も一致した。ログ、試験入力、照合コードは `local/evidence/r6-control-ref/` にある。
- 最終 Release ビルドの WAV は GUI 書き出しと同じ SHA-256 だった。単独の30秒負荷試験で48 kHz／256フレーム、64音、14回の再生中編集を確認した。callback 処理超過は0回、最長0.506 msだった。Project を開く引数を同時に渡した最初の実行は Project の演奏になったため、負荷の測定結果には単独実行の `performance-30s-standalone.json` を用いた。

スピーカー出力の録音・聴取、外部 MIDI 機器の発音時刻、Windows 原版の動的比較は未実施。

後続の共有 Mute については[共有 Mute の実装記録](reconstruction-r6-shared-mute-2026-11-11.md)を参照。
