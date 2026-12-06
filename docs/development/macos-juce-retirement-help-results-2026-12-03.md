# Helpの索引・検索結果と空結果

2026-12-03（日本時間）。Helpの索引と本文検索の表示範囲、行の文字と選択、空結果の案内を専用のReskia面へ移した。既存の一覧がスクロール、選択、AXと記事を開く操作を扱う。[Helpの結果表示](../../apps/desktop/src/appearance/HelpWindow.cpp)

先行のarm64実行ファイルは `7e46c6808e218a36c249fbde04de6b64d4a6c969c67c05f69a81511771144db9`。署名済みZIPから展開した今回のarm64実行ファイルは `0af94c9122fed33ccfacd596a6bb5a2101e52955185aeccc4b4cbd79b96635f8`、ZIPは `949528fc9a91d60dfd15b8dbe0b6ade3d016a0e2645be85daa7bed9c26b7cecf`。標準160件と比較159件のCTest、CT2000X8へ転送した署名とファイルを照合した。[候補](../../local/juce-retirement-dec01/help-results-signed.YGaMNq/) · [保管台帳](../../local/external-storage/juce-retirement-help-results-2026-12-03.tsv)

`Count Study.pro` の作業コピーで、英語2×の索引からEndで末尾の `Segment Triggers and Script Events` へ移り、Homeで先頭の `Flags` に戻った。`Segment` と `Boundary` の結果、未一致からの再検索、行のクリックでの記事表示、Helpを閉じた後の文書への復帰を照合した。先行候補と各行の名前・矩形が一致し、画素比較には文字輪郭の差が残る。日本語1×では変換・取消し・貼り付け、Returnでの記事表示とOS印刷の取消しを確認した。[英語の操作](../../local/juce-retirement-dec01/help-results-accepted.0af94c91/signed-list-en2-direct/help/) · [日本語の操作](../../local/juce-retirement-dec01/help-results-accepted.0af94c91/matched-signed-list-ja1-direct/help/)

英語2×の結果面で初回障害と、Helpを表示したままの2×・1×往復時の障害を発生させた。復旧後に結果を選び、文書へ戻った。確定した索引の診断PNGと実画面の結果領域は、英語325,440画素、日本語81,360画素、倍率復帰後325,440画素の各比較で最大1階調差だった。試験前後のProjectの入力ファイルは一致した。[画素と矩形](../../local/juce-retirement-dec01/help-results-accepted.0af94c91/proof-values.txt) · [倍率復帰](../../local/juce-retirement-dec01/help-results-accepted.0af94c91/signed-list-resize-direct/help/)
