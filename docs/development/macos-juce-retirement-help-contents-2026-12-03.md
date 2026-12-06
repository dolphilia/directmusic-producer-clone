# Helpの目次

2026-12-03（日本時間）。目次の可視行、選択、開閉の三角形を専用Reskia面からAppKitへ提示した。マウスが開閉記号に乗った状態と枝線の表示条件を既存のTreeから取り、開閉・移動・AXはそのTreeが扱う。[目次の描画と入力](../../apps/desktop/src/appearance/HelpWindow.cpp)

先行のarm64実行ファイルは `0af94c9122fed33ccfacd596a6bb5a2101e52955185aeccc4b4cbd79b96635f8`。署名済みZIPから展開した今回のarm64実行ファイルは `48de23b91a637028c652639b38dfabd84025d92bb1d43b07fcfdff3895615`、ZIPは `a2158a4beb61e621cd8f2c8acac941ae5f724e524d2753db1ccee501855f37e1`。標準160件と比較159件のCTestを確認し、CT2000X8への転送前後で署名とファイルを照合した。[候補](../../local/juce-retirement-dec01/help-contents-signed.wcAUQs/) · [保管台帳](../../local/external-storage/juce-retirement-help-contents-2026-12-03.tsv)

`Count Study.pro` でF1から開き、英語2×と日本語1×で目次を21行→1行→21行と開閉した。「Getting Started／はじめに」の行から本文を開き、索引・検索で記事を切り替えた後、元の文書へ戻った。英語1×のAppKitバッキングと日本語のOS印刷取消しも照合した。先行候補と行の名前・AX矩形が一致し、英語2×の開閉記号の最大差は10階調だった。[操作と画素の集計](../../local/juce-retirement-dec01/help-contents-accepted.48de23b9/proof-values.txt)

英語2×の初回描画障害から復旧して開閉と記事移動を確認した。閉じた目次の診断PNGと実画面は、英語349,600画素で最大10階調、日本語87,400画素で最大1階調差だった。試験前後のProjectの入力ファイルは一致した。[英語の復旧と診断](../../local/juce-retirement-dec01/help-contents-accepted.48de23b9/signed-contents-en2-direct/help/) · [日本語の操作](../../local/juce-retirement-dec01/help-contents-accepted.48de23b9/matched-signed-contents-ja1-direct/help/)
