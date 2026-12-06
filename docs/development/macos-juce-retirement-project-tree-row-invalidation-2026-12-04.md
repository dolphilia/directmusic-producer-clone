# Project Treeの描画更新を入力とレイアウトから通知

標準のTreeは、行位置を保持するビューポートの移動・構造変更、行の開閉・選択、並び替え、フォーカスからAppKitへ描画更新を通知する。同じ操作で複数の更新が出るときは一度にまとめる。ドラッグ時は以前と次の挿入線・ドロップ枠の領域を更新する。行とTreeのJUCE描画コールバックからAppKitを更新する処理を外した。入力、配置、アクセシビリティは既存のTreeで扱う。[実装](../../apps/desktop/src/Main.cpp)

署名済みarm64展開候補 `83191f57b14a44f631b3e76a7b0c253581a178ac0d5d5dacff3a431bf83bb69a`。ZIPは `19c226de678194837f2975cfaaadb25d878fdbdf97c435f0c00eaaa5819e4fa8`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件、標準リンクのJUCE入力は `juce_graphics` 18件と `juce_gui_basics` 5件だった。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-project-tree-row-invalidation-signed.4gFboI/) · [外付け保管台帳](../../local/external-storage/juce-retirement-project-tree-row-invalidation-2026-12-04.tsv)

英語2×で通常・行の展開・フォーカス・ドラッグ取消し後を比較し、各状態で行のAXが先行と一致した。4状態で合計429,312画素を照合し、すべて一致した。日本語1×で初回描画失敗から復旧し、選択と改名取消しを確認した。浮動Treeの開閉と矢印、深いTreeの縦横スクロールと元の位置への復帰、保持中と解放後のドラッグ像、試験フォルダーの移動・複製、名前・サイズ順への切替と文書の改名保存を照合した。[行領域の比較](../../local/juce-retirement-dec01/appkit-project-tree-row-invalidation-proof.8rHkd8/comparison.txt) · [各操作の記録](../../local/juce-retirement-dec01/appkit-project-tree-row-invalidation-proof.8rHkd8/)
