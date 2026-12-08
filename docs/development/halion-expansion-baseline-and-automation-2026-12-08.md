# HALion連携拡張の比較基準と公開パラメーター選択

2026-12-08。比較基準は **4421fc95**、macOS 15.8.3（24H241）arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。現行Releaseの実行ファイルのSHA-256は **27493ee11b192c4e2b4202184d708e1f85ef77859b378ed25b528cb69113d47f**。実装前のReleaseを外部ディスクの作業フォルダーに複製した。ガイド曲はSonic Selectionの工場GM、16パート曲は工場GMとModel CのAll Barsを使う。[実施計画](../plans/macos-halion-integration-expansion-plan.md) · [従来のガイド検証](halion-guide-verification-2026-12-08.md)

## 実装前Releaseの出力

| 試験Project | 全区間WAV | 範囲WAV | Core Audio callbackのピーク |
| --- | ---: | ---: | ---: |
| HALion 7のガイド曲 | 384,000フレーム | 6,144 tickから192,000フレーム | 0.40209 |
| Sonic 7のガイド曲 | 384,000フレーム | 6,144 tickから192,000フレーム | 0.40209 |
| HALion 7の16パート、Band境界とReverb | 384,000フレーム | 5,952 tickから198,000フレーム | 0.38720 |

各試行は作業コピーを別プロセスで開いた。WAVは48 kHz・16 bit・ステレオ。ガイド曲の両製品のWAVはバイト一致した。16パートのBand境界とは別に、ポートAとBでパンを左右に振り、Expressionを下げて戻す対照を採った。ポートBの対象音におけるExpression低下時の左の基音振幅は **1,145.54 → 159.81 LSB**。対照パートは **95.33 → 94.23 LSB**。CC91だけを変えた試験では0.60〜1.00秒の残響が **0.964 → 379.551 LSB RMS**。既存の名前付きCC102を含む試験では、切替後3.60〜4.00秒の残響が **287.708 LSB RMS** だった。

同じスコアでWave、明示的なDLS、標準HALion 7、個別割り当てしたSonic 7 VST3を混在させた。Sonic 7の音色を準備した構成で、各音源を一つずつ外した対照WAVとの差の最大値は、それぞれ **769、901、5,374、4,786 LSB** だった。Sonicの共有エフェクトを照合するため、Reverbを組み込んだ発音可能なSonic用Multiを引き続き準備する。[基準値の照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-baseline.dE0FxF/verified.json) · [証拠のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-baseline.dE0FxF/SHA256SUMS)

## HALion 7の公開パラメーター選択

**アドイン → プラグイン音源… → Default → HALion Automation…** から、名前とユニットで公開パラメーターを検索できるようにした。現在値と単位を表示し、PChannelとCC102〜119を指定する。対象のSequence Partを開いて選んだ場合は、同じ操作でCCレーンを足せる。既存の割り当てやProject内のCCイベントに重なるときは明示的な確認を求める。従来の入力は **Edit Routes as Text…** から使える。[選択画面](../../apps/desktop/src/appearance/HalionAutomationWindow_mac.mm) · [既存のラックへの接続](../../apps/desktop/src/appearance/PluginInstruments.cpp)

Releaseの製品コードを使う独立の検証用アプリで、AppKitの検索欄、パラメーター行、Apply／Cancelを操作した。Applyでは保存したProjectにPChannel 1のCC102、公開名 **Reverb.Mix**、VST3 ID **303169537** が入り、Segmentの **qCCL** にCC102が1件入った。Cancelしたコピーではルートとレーンの追加がなかった。従来のテキスト入力からの登録も保存できた。製品Releaseを別起動し、一覧から設定したProjectの全区間と範囲WAVを作った。

既にCC102を含む曲に検索画面からルートを設定し、保存後に書き出した。曲の前半の残響は、ルートを割り当てた場合が **0.514 LSB RMS**、割り当てなしの対照が **113.519 LSB RMS**。曲中にCC102で値を上げた後の残響は全区間WAVで **287.708 LSB RMS**、4,416 tickからの範囲WAVでも丸めて **287.708 LSB RMS** だった。[登録操作と音声の照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-picker.VFRJ2d/verified.json) · [証拠のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-picker.VFRJ2d/SHA256SUMS)

再生コールバックに一覧の検索を入れず、確定時にパラメーター名とIDを再確認する。レーンの編集を準備してからProjectを更新するため、レーンが作れない場合はルートを保存しない。無効なPChannelで両方の文書バイトを保持し、有効な入力で保存・別起動後にルートのデータとレーンがそろうことを既存の **project_session** 試験で確認した。**plugin_shared_midi_channels** と **controller_render** も通過した。[保存処理](../../modules/project/src/session.cpp) · [回帰試験](../../tests/core_tests.cpp)

ミキサー、Sonicの公開パラメーター操作、専用レーンと記録は後続の実装対象。物理出力の聴取はこの試行の測定範囲外。
