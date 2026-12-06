# 共用コンボのAppKitメニュー提示

標準の `ProducerClassicComboBox` では一覧の表示、閉じる操作、マウスからの起動、一覧のアクセシビリティをAppKitへ揃えた。呼び出し元は従来どおり一覧の置き方を指定できる。コンボの選択値と既存コマンドへの配送は引き継いだ。[共用コンボ](../../apps/desktop/src/appearance/ProducerLook.cpp)

署名済み展開候補のarm64実行ファイルは `2ee280b7113fd06fa9866e4e02173d9f6b81b61dcb0f56866c50e8a2a95b3dd9`、ZIPは `62c77560cef73952311f56d1b14d76138112c41458cd2a77c6ee9f69e46ea598`。標準Releaseの160件と比較構成159件のCTestが通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-classic-combo-popup-signed.sFeE0Y/)

- 英語2×と日本語1×で `S3 Study.pro` のDLS Collectionを開き、Instrument、Region、Wave、表示ページの選択、空の候補、ループ長360 framesの確定・Undo／Redo・保存と別起動を確認した。保存DLPは日英とも先行と同じ `783f86b304c0a9f4f438638816ea2da5a23d37a4c8a8d4512f2062326243d6ce`。日本語ではDLS本体と共用コンボ一覧の初回サーフェス失敗から復旧した。[英語](../../local/juce-retirement-dec01/appkit-classic-combo-popup-proof.xThlhx/dls-en2/) · [日本語と復旧](../../local/juce-retirement-dec01/appkit-classic-combo-popup-proof.xThlhx/dls-ja1/)
- 英語2×の `EditPosition.sgp` でSequence Controllerの長い一覧のキー操作、数値の有効範囲、取消し、PBendとRPN 130の保存・履歴・別起動を確認した。保存SGPは先行と同じ `6da61984c60e0918693b395598b180abcc98b2a098aa0374a394c4addf6e9454`。[Sequence Controller](../../local/juce-retirement-dec01/appkit-classic-combo-popup-proof.xThlhx/sequence-rpn-en2/)

標準の `ProducerLook.cpp` から `juce::ComboBox::showPopup()`、`hidePopup()`、`mouseDown()`、`createAccessibilityHandler()` の直接参照は0件。比較構成では4件とも参照する。製品のGUI静的リンクは `juce_graphics` 18・`juce_gui_basics` 5オブジェクトだった。[リンク監査](../../local/juce-retirement-dec01/appkit-classic-combo-popup-signed.sFeE0Y/linkage/)

候補265件と検証資料350件をCT2000X8へ保管し、全件のファイルハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-classic-combo-popup-2026-12-04.tsv)
