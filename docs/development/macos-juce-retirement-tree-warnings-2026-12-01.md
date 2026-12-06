# Delete ProjectとTreeの警告

2026-12-01（日本時間）。段階2。Delete Project、Delete File、Delete Folder、Revert to Savedの本文・記号・ボタンを共用の `NativeMessageBoxBody` と `ClassicWarningPaint` に接続した。長文がボタン帯に重なる場合はReskiaの段落計測に基づいて上余白と段落間隔を詰め、必要に応じて本文の文字サイズを調整する。既存ウィンドウがアクセシビリティと入力を仲介し、既存のProject操作を実行する。[Treeのコマンド](../../apps/desktop/src/Main.cpp) · [共用の警告描画](../../apps/desktop/src/appearance/ClassicWarningPaint.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `1ad100bc4f72f4ca52fc10ee82a9f63043f66d932dd5e9cb4042287747d96c43` |
| アドホック署名済みZIP | `7f3c4e505475bbbf701b016884ef4f7be863a5e82de9aae688fd4eb1f268da2e` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Secondary Slots.pro` | `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010` |

先行候補はRemove All Bookmarksを移した `a81387af…`。新候補を空の場所に展開し、arm64と `codesign --verify --deep --strict`、警告描画のコンパイル依存にJUCEヘッダーを含まないことを確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補と依存](../../local/juce-retirement-dec01/tree-warning-candidate/) · [標準CTest](../../local/juce-retirement-dec01/tree-warning-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/tree-warning-compat-ctest.log)

## Delete Project

作業コピーの `Secondary Slots.pro` を開き、TreeのProject行でShift＋F10からDeleteを選んだ。保存済みProjectの窓は先行と同じ544×149 ptで、英語2×の3ボタンの配置・ヒット領域と本文のAX矩形も一致した。共用の黄色い警告記号を使い、本文は4行に折り返して末尾の `Trash.` まで表示した。画面と診断PNGの比較領域289,344画素で各RGB成分差は最大1だった。開いた直後はCancelにフォーカスし、英語2×のReturnと日本語2×のEscでProject一式のハッシュを保持した。未保存のProjectは2ボタンを表示し、英語2×のEscで開いた状態を保持、日本語2×のDeleteで未保存セッションを閉じる動作を確認した。[保存済みの先行画面](../../local/juce-retirement-dec01/delete-project-final-baseline-en/) · [未保存の先行画面](../../local/juce-retirement-dec01/delete-project-reference-unsaved-en2-retry/) · [英語2×](../../local/juce-retirement-dec01/delete-project-final-return-en2/) · [日本語2×](../../local/juce-retirement-dec01/delete-project-final-esc-ja2-retry/) · [未保存の取消し](../../local/juce-retirement-dec01/delete-project-final-unsaved-en2/) · [未保存の削除](../../local/juce-retirement-dec01/delete-project-final-unsaved-ja2/)

使い捨てのコピーに対して、英語2×のProject File Onlyは `.pro` を移動し、設計ファイル5件は全バイト一致した。日本語2×のDelete Design Filesは `.pro` とProjectフォルダ内の参照先4件を移動した。ケース用にProject外へ置き、相対参照に差し替えた `Toolkit.stp` はTreeで解決でき、無関係な `keep.txt` とともに確定後も全バイト一致した。[Project File Only](../../local/juce-retirement-dec01/delete-project-final-file-only-en2/) · [Delete Design Files](../../local/juce-retirement-dec01/delete-project-final-design-files-ja2/)

日英1×でEscを確認した。初回のサーフェス生成失敗ではAppKitで状態を表示し、同じ画面の2×→1×→2×で生成に失敗した場合は直前のフレームを保持した。復旧後の比較領域289,344画素は変更前と全画素一致した。[英語1×](../../local/juce-retirement-dec01/delete-project-final-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/delete-project-final-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/delete-project-final-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/delete-project-final-resize-en/)

## Treeのファイル・フォルダ・Revert

Treeの `Cue B.sgp`、`Sources` フォルダ、Velocityを編集した `Velocity Study.sgp` で、既存の行メニューからそれぞれDelete File、Delete Folder、Revert to Savedを開いた。英語2×で先行とAX座標・ヒット領域が一致し、Returnで取り消した。Revertの取消し後は編集中のVelocityを保存できた。[Delete File](../../local/juce-retirement-dec01/tree-warning-final-file-en2/) · [Delete Folder](../../local/juce-retirement-dec01/tree-warning-final-folder-en2/) · [Revertの取消し](../../local/juce-retirement-dec01/tree-warning-final-revert-en2/)

使い捨てのコピーで各操作を確定した。ファイル削除では `Cue B.sgp` の1参照、フォルダ削除では `Sources` 内の3参照だけがProjectのRIFFから消えた。Revertの確定後に保存すると、Projectと全設計ファイルが入力と全バイト一致した。[日本語のファイル削除](../../local/juce-retirement-dec01/tree-warning-final-file-confirm-ja2/) · [フォルダ削除](../../local/juce-retirement-dec01/tree-warning-final-folder-confirm-en2/) · [Revertの確定](../../local/juce-retirement-dec01/tree-warning-final-revert-confirm-en2/) · [削除した参照の照合](../../local/juce-retirement-dec01/tree-warning-candidate/removed-references.json)

3ケースを別プロセスで開くと、削除した参照行は消えたままで、Revertした文書は未変更状態で表示された。フォルダ削除後は残存SegmentのDLS参照が欠落したという警告が出た。閉じると `Embedded-before.sgp` が表示され、保存済み素材のハッシュを保持した。Delete Folderの診断PNGと実画面では270,352画素の各RGB成分差が最大1だった。Remove All BookmarksのReturn取消しとExport Audioの入力警告も同候補で再試験した。[フォルダ削除後のDLS警告](../../local/juce-retirement-dec01/tree-warning-final-folder-confirm-en2/missing-references.ax) · [Delete Folderの診断](../../local/juce-retirement-dec01/tree-warning-final-folder-diagnostic-en2/) · [Bookmark確認の回帰](../../local/juce-retirement-dec01/tree-warning-bookmarks-regression-en2/) · [Export Audio警告の回帰](../../local/juce-retirement-dec01/tree-warning-export-warning-regression-en2/)
