# Project Tree外縁のAppKitへの直接配置

ドック時と浮動時のProject Tree枠を `sequence::View` で直接配置し、標準の枠を保持していたJUCE子コンポーネントを外した。配置先の表示・移動・リサイズに枠を追従させ、Treeとグリップに対する前後関係を維持する。比較構成は従来の枠を使う。[実装](../../apps/desktop/src/Main.cpp)

署名済みarm64展開候補 `2bab212aee50b9cb23be4a359d7c324ed47082964adc8a034c65922f07ac6fff`。ZIPは `c65b8bdeec7feeb86f6e241d7d3a46d87a7c1c31ac87f76e6f7ad85eec94b38a`。標準160件と比較159件のCTestが通過した。枠のJUCE描画シンボルは比較構成で確認し、標準は直接配置の更新処理を持つ。再リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残り、描画専用59オブジェクトのJUCEヘッダー参照は0件だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-project-tree-frame-placement-signed.qfyWMy/) · [オブジェクトと再リンク](../../local/juce-retirement-dec01/appkit-project-tree-frame-placement-signed.qfyWMy/linkage/) · [外付け保管台帳](../../local/external-storage/juce-retirement-project-tree-frame-placement-2026-12-04.tsv)

`Windows Focus Baseline.pro` の英語2×で分割線にフォーカスを移し、矢印で184→192→184 ptを確認した。浮動Treeで開閉と選択、右ドックまでの取消しと確定、左右の枠と診断PNGを照合した。左ドックのAXと浮動TreeのAXは先行と一致した。枠の左右と上辺、浮動の上辺と左辺、右ドックの上辺で比較した8,844画素は全画素一致した。日本語1×では枠の初回失敗から復旧し、分割線を操作できた。`S3 Study.pro` では両スクロールバーを使い、行を元の縦横位置へ戻した。[英語・日本語と両スクロールバー](../../local/juce-retirement-dec01/appkit-project-tree-frame-placement-proof.Fx1ZiJ/) · [右への再ドック](../../local/juce-retirement-dec01/appkit-project-tree-frame-placement-proof.Fx1ZiJ/redock/) · [境界画素の比較](../../local/juce-retirement-dec01/appkit-project-tree-frame-placement-proof.Fx1ZiJ/frame-pixels.txt)
