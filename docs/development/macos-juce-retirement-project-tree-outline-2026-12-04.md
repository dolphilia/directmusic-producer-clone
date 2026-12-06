# Project Treeの階層・入力とアクセシビリティ

標準のProject Treeは、子項目と選択、開閉、行の入力とAXを製品側で管理する。既存の開閉状態のXMLと行ID、改名と右クリック、フォルダーと文書のドロップは同じ編集処理へ渡す。描画は既存のReskia面、入力の仲介とクリップは共用のビューポートを使う。比較構成は既存のTreeViewを使う。[Project Treeの実装](../../apps/desktop/src/Main.cpp) · [共用ビューポート](../../apps/desktop/src/appearance/NativeOutlineViewport.h)

署名済みarm64候補 `bae5e30e6e67c5907813e49e2a76731367f7a4fcaf641fb9803c38933016e913` と、ホイール修正を含む `afc0d19454958f5d19b1849fa4c5b138df839413d243bf0f493d9a2bcf6dae81` で、どちらも標準160件と比較159件のCTestが通過した。標準製品の73オブジェクトから `TreeView` と `TreeViewItem` の生成参照は0件。配布候補の `juce_graphics` 18、`juce_gui_basics` 5リンク入力と、描画専用59オブジェクトのJUCEヘッダー参照0件を記録した。[初期署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-project-tree-outline-signed.fZKYbC/) · [ホイール修正候補とリンク監査](../../local/juce-retirement-dec01/appkit-shared-button-base-signed.Jq5ECe/)

- ドックと浮動の開閉、日英、F2とShift＋F10、改名の取消し、名前とファイルサイズによる並び替え、参照Projectの追加と閉鎖を確認した。保存した改名済みSGPは先行と同じ `3e4d93c6…` で、別起動後も改名を表示した。日本語1×の初回描画失敗から回復した。参照ProjectのAXは先行と一致し、表示の22,016画素のうち1,878画素に差があり、最大チャンネル差は6だった。[ドックと浮動、改名と参照Project](../../local/juce-retirement-dec01/appkit-project-tree-outline-proof.bRgJeP/)
- 深いDLS階層の縦ホイールを最初に測った候補では、同じ5入力での移動が先行の210 ptに対し105 ptだった。行上のホイールの扱いを揃え、修正候補の位置 `(−344,373)` と往復の4座標が先行に一致した。英語の8状態、計1,294,592画素とAXが先行と一致した。[初期の測定](../../local/juce-retirement-dec01/appkit-project-tree-outline-proof.bRgJeP/comparison.txt) · [ホイール修正後](../../local/juce-retirement-dec01/appkit-shared-button-base-proof.PTX3ud/tree-comparison.txt)
- フォルダーの移動・取消しとOptionでのコピーを確認した。WavesへToneを運んだ場合の挿入マーカーは両候補で1,885画素、位置も同じで、Esc後に消えた。確定・保存・別起動でToneの2行を確認した。追加時に生成されるGUIDの2箇所を除きDLP内の値は一致し、各1,600バイトのPCM 2件も一致した。[Wavesへのドロップと独立検査](../../local/juce-retirement-dec01/appkit-project-tree-outline-proof.bRgJeP/dls-drop/)
- 浮動TreeからWaveをTimelineへ運び、取消し、配置、Undo／Redo、保存と別起動を確認した。保存SGPは先行と同じ `65fe79dd…` だった。[浮動TreeからのWave配置](../../local/juce-retirement-dec01/appkit-project-tree-outline-proof.bRgJeP/floating-wave/)
