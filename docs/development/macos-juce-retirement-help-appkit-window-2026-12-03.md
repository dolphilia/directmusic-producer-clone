# AppKit所有のHelp窓

2026-12-03（日本時間）。標準起動時はAppKitがHelpのNSWindow、タイトル、リサイズと親子関係を扱う。Helpのコンテンツ用ビューと既存の入力をAppKit窓へ接続した。[Help窓の開閉](../../apps/desktop/src/appearance/HelpWindow.cpp) · [共用AppKit窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

先行のarm64実行ファイルは `debdc357fbe5a446379ad81d4cab401bbb897e469b2205751038b77e795dcb1b`。署名済みZIPから展開した今回は `68c6bd885836c4c467bc65a6c0d8115ff529a658d8d2e87e62839dfd1a46b08d`、ZIPは `ba6b10f6699f62cf93e22f14d0b25407c3b34d21331374b2238c5e14c3c0625e`。標準160件と比較159件のCTestが通過した。CT2000X8への転送前後で候補257ファイルと最終証拠456ファイルを照合した。[候補](../../local/juce-retirement-dec01/help-appkit-window-signed.tPN2Bf/) · [保管台帳](../../local/external-storage/juce-retirement-help-appkit-window-2026-12-03.tsv)

`Count Study.pro` のF1で開いた英語2×のHelpを62 pt右、34 pt下へ移動し、元に戻した。右下から740×508 ptを812×552 ptに広げて元の寸法に戻した。日英でCmd＋Wとタイトルの閉じるボタンを試し、再表示後のコンテキスト記事と文書への復帰を照合した。日本語1×では索引と検索で「セグメント」「発音」を変換し、取消しと記事への移動も確認した。両言語で印刷プレビューを取り消した。試験前後のProjectの入力ファイルは一致した。[操作と画素の集計](../../local/juce-retirement-dec01/help-appkit-window-accepted.68c6bd88/proof-values.txt) · [日本語IMEの操作](../../local/juce-retirement-dec01/help-appkit-window-accepted.68c6bd88/appkit-ja1-ime-direct/help/)

同じ記事を表示した実画面と診断PNGでは、本文の英語833,280画素と日本語208,320画素の差が最大1階調だった。英語の窓移動・サイズ変更の試行では採取時点の記事が異なり、同じ状態で採り直した比較を使用した。日本語では2×切替時の背景面の障害で前フレームを保持し、1×へ戻って再描画した。本文の上矢印は1クリックで位置が115 ptまで16 pt戻った。下矢印は当時の下端位置で変化がなかったため、上下を同じ候補で再試験する。[英語の診断](../../local/juce-retirement-dec01/help-appkit-window-accepted.68c6bd88/matched-appkit-en2/) · [日本語の診断と復旧](../../local/juce-retirement-dec01/help-appkit-window-accepted.68c6bd88/signed-appkit-ja1-retry/)
