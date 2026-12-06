# Project Treeの縦横スクロールバーと表示範囲をAppKitへ移行

2026-12-04。JUCE描画退役の段階6b。標準のProject TreeからJUCEのビューポートを構成していたクリップ、内容領域、縦横スクロールの各コンポーネントを外した。共用のAppKitスクロールバーを使い、表示範囲・スクロール位置・ドロップ境界とReskiaの描画を同じ行座標に揃えた。バーの矢印寸法は従来のTreeに合わせた。子文書へのドロップと浮動Treeのウィンドウホストは既存の経路を使う。[Treeの表示範囲](../../apps/desktop/src/Main.cpp) · [AppKitスクロールバー](../../apps/desktop/src/appearance/AppKitHorizontalScrollbar_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `1b78eba27f3bc41486eae67765ef0e977f1fd72b6f63c4ade104ada7992b16b0` |
| アドホック署名済みZIP | `690025b17db89f7327d0a807bd9c2ae14d5c0cf172c73d6e875bdaf5de1e73a3` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準ReleaseのCTest全160件と比較構成の全159件が通過した。展開したアプリの署名と再リンクした `__TEXT,__text` を照合した。描画専用81オブジェクトのJUCEヘッダー参照は0件。標準の製品オブジェクトからのJUCE Graphicsメソッド・Viewport・ScrollBarの直接参照は0翻訳単位だった。リンク入力には `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-tree-native-viewport-signed.uIP1UT/)

深いTreeで横つまみと縦ホイールを操作し、基準行の座標 (49, 583) → (−344, 583) → (−344, 373) → (49, 583) ptが先行と一致した。縦横の4個の矢印は、いずれも16 pt移動と反対方向への復帰を確認した。英語2×と日本語1×で選択、開閉、メニュー、Esc、フォルダー移動と複製を確認し、AXOutlineの選択・展開・メニューの操作も再試験した。[縦横スクロール、矢印、日英の操作](../../local/juce-retirement-dec01/appkit-tree-native-viewport-proof.tG09cn/)

浮動TreeからのWave配置、Undo／Redo、別起動で `Layer Host.sgp` と48 kHzの範囲WAVが先行と全バイト一致した。実機Core Audioで48 kHzの再演奏を2回行い、停止後のピークは両方0だった。署名済み候補と証拠をCT2000X8へ保管し、ファイルのハッシュと展開した候補の署名を確認した。[Wave配置と48 kHzの記録](../../local/juce-retirement-dec01/appkit-tree-native-viewport-proof.tG09cn/floating-wave/wave-reskia-standard/) · [外部保管台帳](../../local/external-storage/juce-retirement-tree-native-viewport-2026-12-04.tsv)
