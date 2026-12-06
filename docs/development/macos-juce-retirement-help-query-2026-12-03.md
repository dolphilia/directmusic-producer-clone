# Helpの索引と本文検索の標準入力

2026-12-03（日本時間）。標準の索引と本文検索で共用の `PeerTextInput` を使い、入力をAppKitフィールドエディターに渡す。試作の環境変数を外した。入力欄をHelpのコンテンツビュー内に置き、AXのフィールドと `--snapshot-help` の診断PNGから同じ欄を取得する。[Helpの入力](../../apps/desktop/src/appearance/HelpWindow.cpp) · [共用入力](../../apps/desktop/src/appearance/PeerTextInput.cpp)

先行のarm64実行ファイルは `b38fd14d239fd3745afcefaa3df8a7fa141aaefb6663f11b806ffe0cc8959361`。署名済みZIPから展開した今回のarm64実行ファイルは `7e46c6808e218a36c249fbde04de6b64d4a6c969c67c05f69a81511771144db9`、ZIPは `7f98312663e37b2868fc9faac2c8d36002f9f19ca232909b458c139e2ee7ec85`。標準160件と比較159件のCTestを確認し、CT2000X8への転送後も署名とファイルのハッシュを照合した。[候補](../../local/juce-retirement-dec01/help-query-signed.kDNrlH/) · [保管台帳](../../local/external-storage/juce-retirement-help-query-2026-12-03.tsv)

`Count Study.pro` の作業コピーを開き、F1から英語2×の索引で `Segment`、本文検索で `Boundary` を入力した。索引のTabは結果一覧へ移り、検索の未一致表示とReturnで開く記事を確認した。先行の入力欄のAX矩形 `(325, 272, 226, 25)` ptを新しい `AXTextField` でも確認した。比較用のAppKitバッキングを選んだ英語1×でも検索と復帰を照合した。[英語の操作](../../local/juce-retirement-dec01/help-query-accepted.7e46c680-capture/signed-en2-direct/help/) · [AXの集計](../../local/juce-retirement-dec01/help-query-accepted.7e46c680-capture/proof-values.txt)

日本語1×では、索引の「セグメント」の変換候補、Escによる取消しと確定、選択した語の本文検索への貼り付けを確認した。本文検索の「発音」を取り消して確定し、Returnで記事を開いた。日英でOSのPrintを開いて取消し、Helpを閉じて元の文書に戻った。Projectのファイルは試験前後で一致し、日本語試験後に入力ソースとクリップボードを復元した。[日本語の操作](../../local/juce-retirement-dec01/help-query-accepted.7e46c680-capture/matched-signed-ja1-steady-direct/help/)

英語2×で入力欄の枠の初回障害を発生させた。別試行ではHelpを開いたまま2×から1×へ切り替え、保存した直前フレームと復元後の入力を確認した。確定後の診断PNGと実画面を同じ尺度で比べると、4階調を超える差は英語の比較領域1,372,400画素中506画素、日本語の343,100画素中244画素で、入力欄の文字輪郭とキャレットの範囲に収まった。[診断の集計](../../local/juce-retirement-dec01/help-query-accepted.7e46c680-capture/proof-values.txt) · [倍率復帰の記録](../../local/juce-retirement-dec01/help-query-accepted.7e46c680-capture/signed-en2-resize-steady-direct/help/)
