# Project TreeのAX行とホイールをAppKitへ移行

2026-12-04。JUCE描画退役の段階6b。Project Treeの行名、階層、選択の状態と操作をAppKitの `AXOutline` とAX行へ移した。表示範囲の行とその前後をAXに提示し、行名・番号・展開状態、選択、コンテキストメニューを同じプロジェクトモデルへ渡す。行ごとのJUCEコンポーネント、AXハンドラーとホイール入力を外した。背景、行、枝線は既存のReskia描画を使う。この候補ではTreeのビューポートと縦横のスクロールバーにJUCEコンポーネントを使う。[AX行とホイール入力](../../apps/desktop/src/appearance/AppKitProjectTreeRows_mac.mm) · [表示行とモデル](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `014a43f1b6ba0ef8f2568cf2469ac4d07d6adc12a91e34921ff17f8ec8965ed4` |
| アドホック署名済みZIP | `d36be44cd510d13d585e6fb7360265cad05e010fddcf0b03c104246a181fe103` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準ReleaseのCTestは160件、比較構成は159件が通過した。ZIPから展開したアプリの署名と再リンクした `__TEXT,__text` を照合した。描画専用81オブジェクトのJUCEヘッダー参照は0件。標準の製品オブジェクトからのJUCE Graphicsメソッド・Viewport・ScrollBarの直接参照は0翻訳単位だった。リンク入力は `juce_graphics` 18オブジェクト、`juce_gui_basics` 5オブジェクト。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-tree-native-ax-geometry-signed.ATdY4k/)

`Windows Focus Baseline.pro` でAXOutlineと行の役割・番号・階層、選択した行、展開時の公開行をアクセシビリティAPIから取得した。AXPressで行を選び、AXDisclosingで展開・折りたたみ、AXShowMenuでコンテキストメニューを開いた。行の有効状態と横スクロール時の位置は従来の挙動に揃えた。深いTreeの基準行は左端 (49, 583) ptから横に (−344, 583) pt、縦に (−344, 373) ptへ移動し、元の位置に戻った。4点すべて先行と一致した。[AXの操作と縦横スクロール](../../local/juce-retirement-dec01/appkit-tree-native-ax-geometry-proof.qHeoFR/)

英語2×と日本語1×でポインターによる行選択、F2、メニュー、ドラッグとEscを再確認した。浮動TreeからのChime配置、Undo／Redoと保存、別起動を照合し、`Layer Host.sgp` と48 kHzの範囲WAVは先行と全バイト一致した。Core Audioで再演奏と停止を2回確認し、停止後のピークは両方0だった。署名済み候補と検証資料をCT2000X8へ保管した。[浮動Treeと音声](../../local/juce-retirement-dec01/appkit-tree-native-ax-geometry-proof.qHeoFR/floating-wave/wave-reskia-standard/) · [外部保管台帳](../../local/external-storage/juce-retirement-tree-native-ax-geometry-2026-12-04.tsv)
