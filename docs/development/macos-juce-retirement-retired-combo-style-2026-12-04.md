# 旧コンボ一覧の描画を比較構成へ移動

`ClassicComboLook` の選択肢メニューの寸法、枠、項目、配置など5つのJUCEフックを比較構成へ移した。旧 `NativePopupMenuLook` から、JUCEのメニューへReskiaの面とカスタム行を埋め込む経路を撤去した。標準のメニューは引き続きAppKitの提示とReskiaの描画を使い、比較構成は既存のJUCEメニューで開く。[コンボ](../../apps/desktop/src/appearance/ProducerLook.cpp) · [比較構成のメニュー](../../apps/desktop/src/appearance/NativePopupMenuLook.h)

署名済み展開候補のarm64実行ファイルは `6af5120f59dde43b3918a9a9064fa4475d6c63c63067e8b33449b1fce37cb5ab`、ZIPは `f06be6849afaf2b77bc53b9808755dacc0621f7e18644c90c65f9f5f334dfc0a`。標準160件と比較構成159件のCTestが通過した。標準の `ProducerLook.cpp` の `juce::PopupMenu::Options` 自身への直接参照は0件で、比較構成には7件あった。標準製品には `LookAndFeel` の継承と `juce_graphics` 18、`juce_gui_basics` 5の静的リンクがある。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-retired-combo-style-signed.fNo1DU/)

- DLS Collectionを英語2×と日本語1×で開き、Instrument、Region、Wave、ページと空の候補を照合した。日本語では本体とコンボ一覧の初回失敗後に選択できた。ループ長360 framesの確定・取消し・Undo／Redo・保存と別起動を確認した。両方のDLPは先行と全バイト一致し、SHA-256は `783f86b304c0a9f4f438638816ea2da5a23d37a4c8a8d4512f2062326243d6ce`。[英語](../../local/juce-retirement-dec01/appkit-retired-combo-style-proof.OMcebw/dls-en2/) · [日本語と復旧](../../local/juce-retirement-dec01/appkit-retired-combo-style-proof.OMcebw/dls-ja1/)
- 英語2×のSequence Controllerで一覧のPage DownとEnd、Esc、無効な数値、スピン、PBendとRPN 130の追加、履歴・保存・別起動を確認した。保存SGPは先行と全バイト一致し、SHA-256は `6da61984c60e0918693b395598b180abcc98b2a098aa0374a394c4addf6e9454`。[Sequence Controller](../../local/juce-retirement-dec01/appkit-retired-combo-style-proof.OMcebw/sequence-rpn-en2/)
- 英語2×のChordでKeep Constantの子階層、閉じる順番、Functionalityの選択とHide from Chord Rhythmを照合した。3状態の子メニューは合計96,096画素が先行と一致し、診断PNGは364×96 px。履歴と別起動を含む保存SGPは先行と全バイト一致し、SHA-256は `0c7daa9031ffa7e0ec0b2db11f9839473c4ed6d1667060c23a1c9aade1637a04`。[Chordの操作](../../local/juce-retirement-dec01/appkit-retired-combo-style-proof.OMcebw/chord-en2/) · [子メニューの画素比較](../../local/juce-retirement-dec01/appkit-retired-combo-style-proof.OMcebw/chord-keep-constant-pixels.txt)

候補264件と検証資料396件をCT2000X8へ保管し、全件のハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-retired-combo-style-2026-12-04.tsv)
