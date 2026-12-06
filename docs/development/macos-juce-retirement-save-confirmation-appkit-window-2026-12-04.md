# 保存確認のAppKitモーダルとProject Treeの描画

Save Project／Save Allと終了時のプロジェクト保存確認をAppKit所有のモーダルへ移した。既存のReskia面でキャプション、本文と3個または5個のボタンを描く。キャプションでの移動、初期フォーカス、Tab、Return、Esc、ショートカットをAppKitで扱い、保存の選択を既存の文書処理へ戻す。[保存確認の実装](../../apps/desktop/src/appearance/SaveConfirmationWindow_mac.mm)

Project Treeの背景、行、開閉表示、枝線、ドロップ枠とスクロールバーの角は、標準構成で既存のReskia面を使う。行の状態変更は行の領域を更新し、Tree自体の状態変更は親の面を更新する。ドックと浮動Treeの入力とアクセシビリティには引き続きJUCE peerを使う。[Project Treeの実装](../../apps/desktop/src/Main.cpp)

arm64展開候補の実行ファイルは `b598f6d2c9e3c03cedf73619cacaf70130625d0136dfbd6394d043d4b3c598ed`、ZIPは `d4ef8ea396cf6e0d4a4699b0a4276921eed62997750e4a0644d73952bc189338`。標準ReleaseのCTest 160件と比較構成159件が通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-signed.2qxEr3/)

- 英語2×で `Batch Study.pro` のVelocityとQuantizeを編集した。押下中のCancelを確認し、クリックとEscでの取消し後に保存前のSGPが一致した。TabでYes Allへ移動し、Returnで両方保存した。保存SGPは先行候補 `f0f4386c…` と全バイト一致し、別起動でも両方開けた。診断PNGは展開したRGBAの932×230、214,360画素が先行と一致した。[英語の試験](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/signed-save/) · [別起動](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/signed-reopen/) · [画素比較](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/save-diagnostic-pixels.txt)
- キャプションを右へ38 pt、下へ24 pt動かして元へ戻し、1件目をNo、2件目をReturnで保存した。日本語1×では初回描画失敗から復旧し、ショートカットでNo Allを選び、両方のSGPが無変更だった。[ドラッグと個別選択](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/signed-mixed/) · [日本語の初回復旧](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/signed-discard-ja1/)
- 新規プロジェクトにBandを作って終了を選び、Yes・No・Cancelの3ボタンを確認した。Esc、タイトルの閉じるボタン、⌘Wで取り消すたびに再表示でき、最後にNoを選べた。[3ボタンの試験](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/signed-single-keyboard/)
- Project Treeは、先行と候補でマウスと左右キーによる枝の開閉、行からの文書表示を照合した。候補の浮動Treeで初回障害から復旧し、深い階層で横スクロールを確認した。[ドック](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/tree-candidate-branches-en2/) · [浮動と復旧](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/tree-candidate-floating-en2/) · [横スクロール](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/tree-candidate-deep-en2/)

再リンクの実行コードを署名済み展開候補と照合した。標準のアプリ側オブジェクトでJUCE Graphicsを直接参照するコンパイル単位は `LegacyPaint.cpp` と `ProducerLook.cpp` の2件で、シンボル行は848件。描画専用の43オブジェクトではJUCEヘッダーの参照が0件だった。最終リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[リンク監査](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/linkage/summary.json) · [アプリ側の直接参照](../../local/juce-retirement-dec01/appkit-save-confirmation-tree-proof.UQdZEyLJ/linkage/direct-juce-gui-imports.json)

候補253件と試験資料340件をCT2000X8へ保管し、全ファイルのハッシュと展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-save-confirmation-tree-2026-12-04.tsv)
