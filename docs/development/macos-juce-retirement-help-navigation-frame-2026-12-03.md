# Helpのナビゲーション枠

2026-12-03（日本時間）。目次・索引・検索のタブ下部を囲う3辺を、タブの内容の背面に置く専用Reskia面で描いた。既存タブが切替とAXを扱う。[描画と入力](../../apps/desktop/src/appearance/HelpWindow.cpp)

先行のarm64実行ファイルは `48de23b91a637028c652639b38dfabd84025d92bb1d43b07fcfdff3895615`。署名済みZIPから展開した今回のarm64実行ファイルは `4247c98a21fe331a9864b3c0f16ed36a85aa34a7bd11f3b1fd31719301d90722`、ZIPは `0746d4bc41a4dc245363637d7c6f912452817490931d8bf4bb509436afeb867f`。標準160件と比較159件のCTestを確認し、CT2000X8への転送前後で候補257ファイルと証拠279ファイルを照合した。[候補](../../local/juce-retirement-dec01/help-navigation-frame-signed.aMox3Y/) · [保管台帳](../../local/external-storage/juce-retirement-help-navigation-frame-2026-12-03.tsv)

`Count Study.pro` のF1からHelpを開いて目次から記事を選んだ。ナビゲーションを隠して再表示すると記事と目次が復帰し、索引と検索へ切り替えられた。先行候補との差は、英語2×のナビゲーション周囲416,640画素で最大3階調だった。枠の診断PNGと実画面の比較では、右辺が一致し、左辺と下辺の接点付近で英語2×は5画素、日本語1×は2画素が4階調を超えた。[操作と画素の集計](../../local/juce-retirement-dec01/help-navigation-frame-accepted.4247c98a/proof-values.txt)

英語2×の初回描画と1×への変更時に面の作成を各1回失敗させ、描画復旧を確認した。日本語1×ではOS印刷を取り消して記事に復帰した。試験前後のProjectの入力ファイルは一致した。[英語の初回復旧](../../local/juce-retirement-dec01/help-navigation-frame-accepted.4247c98a/signed-frame-en2-direct/help/) · [倍率往復](../../local/juce-retirement-dec01/help-navigation-frame-accepted.4247c98a/signed-frame-resize-direct/help/) · [日本語の操作](../../local/juce-retirement-dec01/help-navigation-frame-accepted.4247c98a/matched-signed-frame-ja1-direct/help/)
