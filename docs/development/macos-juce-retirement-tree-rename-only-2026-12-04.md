# Project Treeの改名をAppKitに統一

Project Treeの改名欄を標準ではAppKitから開く。最初の取り付けやフォーカス取得が間に合わない場合は、同じ改名要求が有効な間だけ次のメッセージ処理で再試行する。閉じる、選択を更新する、続けて改名する操作で以前の要求が無効になる。JUCEの `TextEditor` に切り替える処理は比較構成で使う。[改名とフォーカス](../../apps/desktop/src/Main.cpp)

署名済み展開候補のarm64実行ファイルは `c2fc531f2add7609b30b4a399b6a4e926b0be246a2d526bece9827cf31975b30`、ZIPは `7186382f3a75b1ecffcc9283e56557eed9e83c741b7c02e3d5b8b68f402c3d77`。標準Releaseは160件、比較構成は159件のCTestが通過した。標準の `Main.cpp` に `juce::TextEditor` のコンストラクターへの直接参照は0件だった。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-tree-rename-only-signed.8VFBBi/)

`Windows Focus Baseline.pro` の `DenseStrips` をドックしたTreeからF2で改名した。日本語はIME候補を表示してEscで取り消し、再入力した「日本語」をコピー・貼り付けして確定した。入力枠の初回描画失敗からの回復と、Treeへのフォーカス復帰を確認した。英語では編集中のUndo／Redo、Esc、再入力と確定を確認した。両言語で別起動により新しい文書名を確認し、試験前の入力ソースとクリップボードを復元した。保存SGPは先行と一致し、SHA-256は日本語 `57b2439758c581053b821598d6191959e0f0d5f26c1b5d010bd19c479dfeb823` と英語 `391f0b3638850ffecc8f714176829de924ffb6c59da13446939253590b1ea62e`。[日本語の操作](../../local/juce-retirement-dec01/appkit-tree-rename-only-proof.RwUVCs/ja-direct/) · [英語の操作](../../local/juce-retirement-dec01/appkit-tree-rename-only-proof.RwUVCs/en-direct/) · [先行の検証](macos-juce-retirement-project-tree-insertion-and-rename-2026-12-03.md)

英語2×の浮動Treeでは、Shift+F10のRename、選択中の `DenseStrips`、EscとTreeへの復帰、F2からの確定・保存・別起動を確認した。浮動窓の入力欄はウィンドウのAX一覧では取得できず、フォーカス中の要素と選択文字を直接照会した。保存SGPのSHA-256は先行のドックから同名へ改名した結果と同じ `3e4d93c613c893fc16c5a65e2b8a0c55e6bc345a3ca26f7a0ec4c87f91026b24`。[浮動Treeの操作](../../local/juce-retirement-dec01/appkit-tree-rename-only-proof.RwUVCs/float-en2-focused/) · [浮動Treeから別起動](../../local/juce-retirement-dec01/appkit-tree-rename-only-proof.RwUVCs/float-reopened-en2-focused/)

候補264件と検証資料259件をCT2000X8へ保管し、全件のハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-tree-rename-only-2026-12-04.tsv)
