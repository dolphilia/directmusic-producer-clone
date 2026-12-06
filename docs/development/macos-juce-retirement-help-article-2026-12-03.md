# Helpの本文・表・リンク

2026-12-03（日本時間）。本文の段落、見出し、箇条書き、表とリンクをReskiaの組版で描く。幅と文字サイズが変わったときに組み直し、スクロール時は同じ段落を表示範囲内で再利用する。日本語の通常・太字にはHiragino Sansを使い、同じ段落の欧文にはLucida Grandeを使う。既存のViewportがスクロールとフォーカスを扱う。[本文の描画と操作](../../apps/desktop/src/appearance/HelpWindow.cpp) · [段落組版](../../apps/desktop/src/sequence/SequenceRaster.cpp)

先行のarm64実行ファイルは `4247c98a21fe331a9864b3c0f16ed36a85aa34a7bd11f3b1fd31719301d90722`。署名済みZIPから展開した今回は `dfa81905415aa43fd24c88d2c4449b17248e6eae91f86ab09c1ff25e4ee7930f`、ZIPは `c9416bccd107f1fca662d5cf4e5bc8f48fb40ba0e5a932336186fedbf5306c61`。標準160件と比較159件のCTestが通過した。CT2000X8への転送前後で候補257ファイルと証拠374ファイルを照合した。[候補](../../local/juce-retirement-dec01/help-article-signed.yeOmsp/) · [保管台帳](../../local/external-storage/juce-retirement-help-article-2026-12-03.tsv)

`Count Study.pro` のF1からHelpを開いた。英語2×と日本語1×で、セグメントの記事からContainerをマウスとTab・Returnで開いた。「Pattern Editor and Part Displays／パターンエディターとパート表示」の見出しと表のAX名・矩形は先行候補と一致した。ナビゲーションの隠す・再表示後の折り返し、2段の文字拡大、ページとつまみ、履歴での243 pt／258 ptの復元を照合した。下矢印をクリックした試行では両言語とも位置が0 ptのままだった。下矢印の当たり判定は別途確認する。[操作と画素の集計](../../local/juce-retirement-dec01/help-article-accepted.dfa81905/proof-values.txt)

本文の診断PNGと実画面の差は、英語833,280画素と日本語208,320画素で最大1階調だった。先行候補との比較で4階調を超えたのは英語75,032画素と日本語45,431画素だった。英語2×の初回作成を失敗させた後に記事を再描画できた。日本語1×では2×に切り替えた際に直前の面を保持し、1×に戻して同じ記事を再描画した。[英語の証拠](../../local/juce-retirement-dec01/help-article-accepted.dfa81905/signed-article-en2/) · [日本語の証拠](../../local/juce-retirement-dec01/help-article-accepted.dfa81905/signed-article-ja1/)

両言語のAppKit印刷プレビューを表示して取り消し、Helpを閉じて文書へ復帰した。試験前後のProjectの入力ファイルは一致した。[英語のプレビュー](../../local/juce-retirement-dec01/help-article-accepted.dfa81905/signed-article-en2/print-preview.png) · [日本語のプレビュー](../../local/juce-retirement-dec01/help-article-accepted.dfa81905/signed-article-ja1/print-preview.png)
