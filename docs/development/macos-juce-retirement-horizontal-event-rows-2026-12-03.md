# 横Timelineのイベント行と `juce_gui_extra`

2026-12-03（日本時間）。Marker、Lyric、Groove、Band、Mute、Chord、ChordMap、Signpost、Style、Segment Trigger、Script Routine、Parameter ControlとWaveの本体を、通常起動のReskia経路へ接続した。既存の行配置、選択と入力を使う。[横Timelineの標準経路](../../apps/desktop/src/editors/Timeline.cpp)

先行のarm64実行ファイルは `9b4da36d9faf163f4c41f5e464065e3bf13825553987a4c9dd9c0a8bc9f920c4`。署名済みZIPから展開した今回は `0a38dc9009c2b7134a0959e4b2f77edc6a22df8359d2806b152abc10c450d755`、ZIPは `2e56c239cb97680c6a515cabb698c3474c4edf4d2b0805e3aed0fc3750be0f8f`。標準160件と比較159件のCTestが通過した。CT2000X8への転送前後で候補257ファイルと証拠193ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-event-rows-without-gui-extra-signed.LdmaFm/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-event-rows-2026-12-03.tsv)

英語2×で `Segment1.sgp`、`Embedded.sgp`、`External.sgp`、`Trigger Score.sgp`、`Velocity Arrangement.sgp`、`Layer Host.sgp`、`SfxAlarm.sgp`、`00 Integrated Segment.sgp` を通常のTreeと文書の入口から開いた。それぞれ、試験切替を有効にした先行と今回の候補の専用PNGは全バイト一致した。実画面、AXと入力ファイルの照合も保存した。見出し、要約、Variation、重なりと位置線の旧下地を続けて扱う。[8素材の集計](../../local/juce-retirement-dec01/horizontal-event-rows-accepted.0a38dc90/proof-values.txt)

標準から `juce_gui_extra` を外した。最近使ったProjectは既存の改行区切りの設定値を読み込み、4件の上限と直近順を維持する。署名候補で同名をフルパスで区別し、存在しないProjectをメニューから省き、選び直したProjectが別起動でも先頭にあることを確認した。Ninjaの実行ファイルを構成するコマンドでは、`juce_gui_extra` のコンパイル元とリンク入力の該当が標準0件、比較各1件だった。[Projectの履歴と別起動](../../local/juce-retirement-dec01/horizontal-event-rows-accepted.0a38dc90/signed-recents/) · [リンク入力の集計](../../local/juce-retirement-dec01/horizontal-event-rows-accepted.0a38dc90/link-dependencies.txt)
