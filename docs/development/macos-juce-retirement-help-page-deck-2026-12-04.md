# Helpの目次・索引・検索のページとタブ

標準のHelpナビゲーションで `juce::TabbedComponent` と `juce::TabbedButtonBar` を外した。共用のReskiaタブが目次・索引・検索を切り替え、アプリ側でページの配置と入力の移動を扱う。Helpの独立窓と内容枠は既存のAppKit面を使う。[Helpのナビゲーション](../../apps/desktop/src/appearance/HelpWindow.cpp) · [共用ページの実装](../../apps/desktop/src/appearance/NativePropertyPageDeck.cpp)

署名済みarm64展開候補は `d1915a8ec4837c0e14f2deb95a37b0df46e2ca3c6133161591418d995a6a3006`、ZIPは `43caf046e302318e7340ec49d42d084518a62e58c5d25d157cc964031e67add3`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補と監査](../../local/juce-retirement-dec01/appkit-help-page-deck-signed.BhXaqi/) · [外付け保管台帳](../../local/external-storage/juce-retirement-help-page-deck-2026-12-04.tsv)

英語2×でF1から開いたHelpのAX、リサイズ後の矩形、タブ帯47,840画素とナビゲーション領域405,000画素が先行と一致した。日本語1×ではタブ面の初回描画失敗から復旧し、診断PNGを採取した。[座標・AX・画素](../../local/juce-retirement-dec01/appkit-help-page-deck-proof.lrshA0/comparison.txt) · [日本語の復旧](../../local/juce-retirement-dec01/appkit-help-page-deck-proof.lrshA0/candidate-recovery-ja1/)

英語2×と日本語1×で、目次、索引と検索の該当なし・本文の一致、Return、記事の戻る・進む、印刷取消しと文書への復帰を確認した。検索入力でのTabは検索結果へ移動し、Shift＋Tab直後のAXは検索入力を示した。英語でこのフォーカスの記録は先行と一致した。[日英の操作](../../local/juce-retirement-dec01/appkit-help-page-deck-proof.lrshA0/full-verified/) · [先行のフォーカス](../../local/juce-retirement-dec01/appkit-help-page-deck-proof.lrshA0/prior-full-verified/)
