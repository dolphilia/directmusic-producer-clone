# Project Treeの描画用行座標

標準の描画は、Project Treeの開いている項目を辿って、行の位置・幅・字下げと枝線の深さを計算する。描画面へ渡す座標から `TreeViewItem::getItemPosition` と `TreeView` の行検索を外した。長い項目名はReskiaで測った幅を項目ごとに再利用する。入力、選択、スクロールの状態は既存のTreeViewとビューポートを使う。[Project Treeの描画処理](../../apps/desktop/src/Main.cpp)

署名済みarm64展開候補は `bcb8e2658c5a1e5b65f4b5d9f49bf264fa24cefadefa155204134d5af6e7cb9e`、ZIPは `91cc72a1aeb00d6b39a3a6e91f512256200b855571cd44839e4ca62357df96b3`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-project-tree-row-layout-signed.LY4PYH/) · [外付け保管台帳](../../local/external-storage/juce-retirement-project-tree-row-layout-2026-12-04.tsv)

英語2×の通常、展開、フォーカス、ドラッグ取消しと、深いDLS階層の縦横スクロールを照合した。8状態のAXと切り出した1,327,616画素が先行と一致した。行の位置は `(49,583) → (−344,583) → (−344,373) → (49,583)` と移動し、両軸の往復で元に戻った。浮動Treeの開閉と矢印キー、フォルダーの移動とコピー、日本語1×の初回障害からの復旧も確認した。[英語の画素と座標](../../local/juce-retirement-dec01/appkit-project-tree-row-layout-proof.f6UAx9/comparison.txt) · [浮動・日英・フォルダー](../../local/juce-retirement-dec01/appkit-project-tree-row-layout-proof.f6UAx9/)

`Meter Study.pro` に `Tempo Study.pro` を参照として追加した。共用ルートを隠した状態のProject 2行は、表示順とAXの矩形が先行と一致した。22,016画素中1,840画素に差があり、最大チャンネル差は5だった。参照を閉じた後も素材のハッシュが一致した。[参照Projectの比較](../../local/juce-retirement-dec01/appkit-project-tree-row-layout-proof.f6UAx9/reference-tree-comparison.txt)
