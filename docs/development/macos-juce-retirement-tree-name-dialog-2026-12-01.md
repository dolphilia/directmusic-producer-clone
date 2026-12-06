# TreeのRenameダイアログ

2026-12-01（日本時間）。段階2。Tree内のBandなどを改名する `Rename` に、New Project、Add Bookmark、Rename Motifと同じ `NameEntryContent` を接続した。表題、本文、ラベル、枠、ボタンを専用Reskiaビューで描き、AppKitで名前全体の事前選択と編集を行う。既存のウィンドウがモーダル結果を仲介し、編集対象の文書とセッション、リビジョンを確認してから従来の編集を実行する。[共用コンテンツ](../../apps/desktop/src/appearance/TextEntryContent_mac.mm) · [Treeの編集処理](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `9cf932d6367eb043b92b42fe2b1181e4aaacbeb9229098b624c7344523d17967` |
| アドホック署名済みZIP | `11428a05935c845a84ca3eece67da783a56d20ca64e55f6b91e0b0df39b1a1e3` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Secondary Slots.pro` | `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010` |
| 入力 `Toolkit.stp` | `9cbc7c94ccb739f9081d8165f96fb717927203c1047ef715cb83f5a0c8e638e3` |

先行候補はAdd BookmarkとRename Motifを移した `cdb8d9b3…`。新候補を空の場所へ展開し、arm64と `codesign --verify --deep --strict`、専用ビューのコンパイル依存にJUCEヘッダーを含まないことを確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補と依存](../../local/juce-retirement-dec01/tree-name-candidate/) · [標準CTest](../../local/juce-retirement-dec01/tree-name-local-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/tree-name-compat-ctest.log)

`Secondary Slots.pro` を開き、Treeの `Toolkit.stp` → `Toolkit` → `Bands`（日本語で音色セット）→ `Band` を選び、F2を押した。英語2×で名前全体の事前選択、OKへのTabとShift＋Tabでの復帰、Cancelの押下、Escを照合した。空欄でReturnを押すと `Enter a name` が表示され、続けて保存してもProjectと参照ファイルは入力と全バイト一致した。[先行画面とEsc](../../local/juce-retirement-dec01/tree-name-baseline-en-retry/) · [TabとCancel](../../local/juce-retirement-dec01/tree-name-cancel-en2/) · [空欄警告](../../local/juce-retirement-dec01/tree-name-validate-en2/)

英語2×の `Lifted Band` と日本語2×の `バンド名確認` は、開いた直後のキー入力で既存の名前を置換した。Returnで確定し、Undo／Redo、Projectの保存と別プロセスのTreeでの復元を確認した。各言語の `Toolkit.stp` は先行候補と全バイト一致し、入力からは対象Bandの `UNAM` だけが変わった。ProjectはStyle参照のサイズと更新時刻を揃えると入力・先行候補と一致した。[英語での保存](../../local/juce-retirement-dec01/tree-name-save-en2/) · [日本語での保存](../../local/juce-retirement-dec01/tree-name-save-ja2/) · [独立したRIFF照合](../../local/juce-retirement-dec01/tree-name-candidate/save-verification.json)

英語2×の画面は350×184 ptで、AppKitのAXは欄とボタンの各辺を1 pt広く報告した。本文の字形の上端は先行と一致し、選択中の名前では先行より2画素下だった。画面と診断PNGの比較では、表題・本文とボタン周辺で各RGB成分差の最大値は1、選択中の名前欄では12だった。[本文の比較](../../local/juce-retirement-dec01/tree-name-cancel-en2/description-comparison.json) · [名前欄の比較](../../local/juce-retirement-dec01/tree-name-cancel-en2/field-comparison.json) · [診断の画素差](../../local/juce-retirement-dec01/tree-name-cancel-en2/diagnostic-comparison.json)

日英1×でも名前全体の事前選択、TabとCancelを確認した。初回の生成失敗ではAppKitで状態を表示した。同じ画面の2×→1×→2×で生成に失敗した場合は直前のフレームを保持した。復旧後、表題・本文とボタン領域は変更前と全画素一致し、選択中の入力欄は各RGB成分差が最大12で、名前と選択を保持した。共用するNew Projectの英語2×でもTab、Cancel、診断PNGを再試験した。埋め込みContainerとToolGraphからの同じRenameと、倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[英語1×](../../local/juce-retirement-dec01/tree-name-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/tree-name-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/tree-name-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/tree-name-resize-en-retry/) · [New Projectの回帰](../../local/juce-retirement-dec01/tree-name-project-regression-en2/)
