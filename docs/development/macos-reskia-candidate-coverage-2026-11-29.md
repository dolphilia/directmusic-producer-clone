# DLS WaveのEdit GUIDと展開候補の描画確認

## 候補と条件

先行のPatternとSegment Edit GUIDの比較で使ったarm64展開候補を使用した。ソースはGit `d9ecc76d24957baf4ba44a608b47870a14746811` と作業差分。実行ファイルのSHA-256は `37cce9f9b7fc15422d71445190449b062dd360cc619e7cfbbba5138d1c1d9c79`、ZIPは `8ddd6846f42d4c98cf4fdb2df4c3abc7eefe7bfae5204f16a84b584a8a34827e`。両Release構成でCTest各159件が成功し、同じ候補で先行の範囲WAV 9ケース18本と強制失敗からの復帰を確認済み。今回のコード変更はなく、同じ署名済み展開物を再使用した。[候補と先行試験](macos-reskia-pattern-part-input-2026-11-29.md#更新した配布候補の回帰)

証拠のルートは外部ディスクの `scratch/reskia-marker-persist.NTFiLw/`。通常操作の比較では両方式で `PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_RESKIA_TRACE=1` を指定した。Reskiaの部品・編集面・フレームの切替を旧方式では0、Reskia方式では1に揃えた。

## DLS Waveの専用窓と子ダイアログ

`local/evidence/r7-gui/s3-input` の `S3 Study.pro` を方式ごとに複製した。入力 `S3 Collection.dlp` のSHA-256は `ee1e6cc4be192ff71fc58301d8bc4a27aa5fd2dd342757016d37202f41c3637f`。英語1280 pt、2倍でTreeの `S3 Collection.dlp`、`Conditional Collection`、`Waves` を開いた。`330 Hz` の文字部分を右クリックし、PropertiesからInfo、Edit GUIDを開いた。比較画像でメニューのProperties行を確認し、クリック位置はメニューの実寸を使った。[WaveのProperties入口](../../apps/desktop/src/Main.cpp#L8176) · [GUIDダイアログと保存](../../apps/desktop/src/editors/ProducerProperties.cpp#L7701)

対応するInfoとGUIDダイアログの項目・ボタンの矩形は両方式で一致した。読み取り専用欄の全選択では同じ現在値を取得し、最初はOKが無効、Create New GUIDの後は有効だった。Escで閉じると全入力のハッシュは一致し、開き直すと最初の値が戻った。もう一度生成し、OKとCommand＋S、Undoと保存、Redoと保存を順に実行した。別起動の同じWaveでRedoした値を確認した。

独立したRIFF読み取りでは、DLSの最初のpool Waveのオフセット96,714にある `guid` チャンクの16バイトだけが変わった。同じWaveの別の識別子、PCM、Region・pool cueを含む残りのバイトはすべて一致した。Undo後のDLPは入力と全バイト一致し、Redo後と別起動のDLPはそれぞれの確定時に一致した。両方式で別々にGUIDを生成している。入力と出力は `part/dls/part-candidate-{legacy,direct}/{apply,reopened}/`、独立照合は `part/dls/verify.py` と `part/dls/comparison.json`。

Reskiaの通常操作ではTreeのコンテキストメニュー、DLS波形、Propertiesのタブ、共通アラートと入力欄をAppKitバッキングに提示した。両方のReskia実行ログでJUCE描画・合成への暗黙のフォールバックを観測しなかった。メニュー、親パネル、子ダイアログの画像・AXと `runtime.log` をケース別ディレクトリに保存した。

保存したProjectをそれぞれ別起動し、Hostを通常再生した。48 kHzの実機Core Audioで両方式ともDLS 15,719フレームを生成し、外部コールバック欠落・期限超過・ルーティング欠落は各0件だった。オフラインでは変更前後の0〜3072 tickを別々に書き出した。48 kHz、96,000フレームの非無音WAV 4本は全バイト一致し、SHA-256は `a5ef9181803b52082e9f411d4759f5d40fa54911419987ae2b9f9f7793b48724`。証拠は `part/dls/part-candidate-{legacy,direct}/playing/dls-callback.json` と `part/dls/wav/comparison.json`。

## 同一候補の通常描画ログ

先行ケースの操作手順を使い、下表の窓を同じ展開候補で表示した。入力のフォルダーを方式別・ケース別に複製し、スクリプト・画像・AX・実行ログを `integration/` 以下に保存した。ここでは通常描画のログを収集し、旧方式との個別比較は表の既存記録に対応づけた。

| ケースと素材 | 今回の通常操作と実際に描かれた領域 | 証拠の場所 |
| --- | --- | --- |
| 内蔵Pattern、`S4 Integration.pro` | `Embedded` のPattern子ビューを通常再生し、位置線の移動と停止を確認した。背景・罫線・トラック、子ビューの境界とロールはAppKitバッキング。ロールの一時画像もReskiaで描いた。 | `integration/pattern/pattern-candidate-direct/`。[先行比較](macos-reskia-export-progress-backing-2026-11-29.md#音符位置線の回帰) |
| 縦Timeline、`Transport.pro` | Clock Timeループの折返し、再生位置と停止を確認した。縦の背景と各列をAppKitバッキングへ提示した。 | `integration/clock/clock-candidate-direct/`。[先行比較](macos-reskia-vertical-backing-2026-11-29.md) |
| Output Status、`Meter Study.pro` | 32チャンネルを表示し、横スクロールで右端に到達、右端のMute、左端への復帰を確認した。メーターとスクロールバーはAppKitバッキング。 | `integration/output/candidate-direct/`。[先行比較](macos-reskia-output-channel-name-scroll-2026-11-29.md) |
| Container／ToolGraph、`Container ToolGraph Proof.pro` | 各文書名とContainer Aliasの取消し・確定・Undo／Redo・保存と別起動を確認した。Containerの参照をPlay Aliasで試聴した。入力欄、一覧とToolGraphの割当セルをAppKitバッキングで描画。 | `integration/graph/candidate-{container,toolgraph}-direct/`。[先行比較](macos-reskia-container-input-2026-11-29.md) |
| 日本語Help、`Count Study.pro` | 900 ptのアプリでF1から開き、索引と検索に「セグメント」を入力し、結果を表示して閉じた。本文・リンク・一覧・入力はAppKitバッキング。 | `integration/help/candidate-direct/help/`。[先行比較](macos-reskia-help-scroll-2026-11-29.md) |
| DLS Wave・Pattern Part・Segment GUID | 上記DLS Waveと先行のPattern Part、Segment Edit GUIDの同一候補の試行。 | `part/`。[先行比較](macos-reskia-pattern-part-input-2026-11-29.md) |

通常の16実行で、実行ログの描画名91件を識別した。対象ログで記録された暗黙のJUCE描画・合成、バッキング選択失敗、途中で途切れた描画行は各0件。描画名はログ上の重複を除いた名称で、台帳の画面や表示状態の総数とは別に扱う。ログの集計は `integration/audit.py` と `audit.json`。Containerの初回ドライバーでは保存後に独立検査スクリプトの参照が欠けて終了したため、同じ保存物に対して独立検査を実行し、別起動後のファイルも照合した。結果はContainerの `edit/follow-up-verifier.log`。

## 横Timelineの応答時間

同じ展開候補と `Event Track Study.pro` を使い、英語1280 pt・2倍で旧方式、Reskia、Reskia、旧方式の順に比較した。毎回同じ入力の作業コピーを使用した。再生中にスクロール16入力、ズーム12入力を送り、イベントの送信時刻とScreenCaptureKitの表示時刻を照合した。画面上のタイムライン領域で広い変化を検出し、最初の更新までの時間を求めた。入力、画面、計測値は `integration/performance/` の `candidate-{legacy,direct}-{1,2}/` と `timing.json`。各回の入力ハッシュ一覧のSHA-256は `e673237265982c5500cf2ca48429a3e3a236bdb936d3567fb858e6cac6e58f30`。

| 方式 | スクロールのp95 | ズームのp95 | 再生中のCanvas描画p95 |
| --- | ---: | ---: | ---: |
| JUCE 1回目 | 57.49 ms | 38.19 ms | 0.99 ms |
| Reskia 1回目 | 76.25 ms | 69.70 ms | 8.61 ms |
| Reskia 2回目 | 75.01 ms | 79.77 ms | 8.59 ms |
| JUCE 2回目 | 58.60 ms | 43.14 ms | 1.01 ms |

各方式の全入力を画面上で観測した。4回ともtick 11,520・7.5秒で自然終了し、実機Core Audioの外部コールバック欠落・期限超過・ルーティング欠落は各0件。ReskiaのAppKitバッキングのp95は両回11.46／11.55 msだった。ズームの応答差は両回で再現した。

別の診断試行で、同じ再生中のスクロール・ズームに合わせて4秒間、2 ms間隔でメインスレッドをサンプリングした。Reskia側は1,702サンプルのうち、主な描画経路でステータスバーのラベルに193件、その中の文字の輪郭描画に176件、Timelineの位置線描画に33件を記録した。JUCE側の主な対応箇所はステータスバーのラベル3件、位置線描画28件だった。Reskia側の診断試行では期限超過1件があった。このサンプリング付き試行は表の応答計測とは分けて扱う。スタックと操作記録は `integration/performance/candidate-{legacy,direct}-sample/painter-sample.txt` と同じディレクトリの `stopped.json`。次はステータスバーの輪郭描画を短縮し、ステータスの文字・配置と両方式の応答時間を再比較する。[ステータスバーのラベル](../../apps/desktop/src/Main.cpp#L2372) · [Reskiaの文字輪郭描画](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L355)

全対象面の統合検証と異なる倍率の物理画面間の移動は未完了。実機は引き続きEV2785の1台を列挙した。既定切替は保留する。
