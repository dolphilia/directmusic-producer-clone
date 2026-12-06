# Project Treeの行クリックとドラッグ開始をAppKitへ移行

2026-12-04。JUCE描画退役の段階6b。Project Treeの行に対するクリック、開閉、ダブルクリック、右クリック、ドラッグ開始を直接AppKitから受け取る。クリック位置とインデントは、既存の行描画と同じ配置から算出する。非アクティブな浮動Treeでも最初の行クリックを受け取る。この候補では既存のJUCE行のアクセシビリティとビューポートのスクロールを使う。[行のAppKit入力](../../apps/desktop/src/appearance/AppKitProjectTreeRows_mac.mm) · [行配置とモデル](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `43929d9f537645421ebb120e55735de25dbccad76d2042946dc1d03551e1df96` |
| アドホック署名済みZIP | `99e983885d7de51f8d984e5bce5d0a7c5464c7d9e75860cff03a82f932cdd191` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準ReleaseのCTestは160件、比較構成は159件が通過し、展開アプリの署名を検証した。描画専用81オブジェクトのJUCEヘッダー参照は0件だった。標準の製品オブジェクトからのJUCE Graphicsメソッド・Viewport・ScrollBarの直接参照は0翻訳単位。`juce_graphics` 18オブジェクト、`juce_gui_basics` 5オブジェクトがリンク入力に残る。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-tree-native-first-click-signed.wR95bs/)

`Windows Focus Baseline.pro` の英語2×と日本語1×で行選択、開閉、F2からの改名と取消し、ドラッグの保持とEscを確認した。英語のドック表示で右クリックのSort Treeから並べ替え、Shift＋F10で改名してSGPに保存した。日本語の浮動Treeで右クリックの親子メニューとEscを確認した。深い表示で横のつまみと縦のホイールを使い、始点へ戻した。フォルダーの移動、Escでの取消し、Optionでの複製も照合した。[行・メニュー・スクロール・フォルダー](../../local/juce-retirement-dec01/appkit-tree-native-first-click-proof.4qAm9X/)

浮動Tree最初の押下から `Layer Study.pro` のChimeをWaveレーンへ運び、Escと確定、Undo／Redo、保存と別起動を確認した。`Layer Host.sgp` と別起動からの0〜6,144 tick・48 kHzのWAVは先行と全バイト一致した。実機Core Audioは48 kHzで、Wave発音と停止を2回確認した。停止後のピークはいずれも0だった。署名済み候補と検証資料をCT2000X8へ保管し、ハッシュと署名を確認した。[浮動Treeでの配置と再生](../../local/juce-retirement-dec01/appkit-tree-native-first-click-proof.4qAm9X/floating-wave/wave-reskia-standard/) · [外部保管台帳](../../local/external-storage/juce-retirement-tree-native-first-click-2026-12-04.tsv)
