# ドックされたProject TreeをAppKit主窓へ直接配置

2026-12-05。段階6b。ドック時と浮動時のProject TreeはAppKit側の座標を使って、行、スクロールバー、改名欄、メニュー、ドラッグ像を配置する。ドック枠と幅調整・取っ手も同じ主窓から配置する。行と枠の配置に使っていたJUCEの `ComponentListener` と `ComponentPeer` 参照を外した。Treeの選択・ファイル操作と他のエディターへのドロップには既存のコンポーネントとモデルを使う。[Treeの配置と操作](../../apps/desktop/src/Main.cpp) · [ドック取っ手と幅調整](../../apps/desktop/src/appearance/AppKitProjectTreeDockControl_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `36ff9613afd116c63d679f296bfeb21bf7743469c182cc0f291a6d4592953ae5` |
| 署名済みZIP | `977e4823982ed14290b0afa9b5567773d0487af533561bcff4495b4892331d51` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Windows Focus Baseline.pro` の英語2×と日本語900 pt・1×で、選択、枝の展開、F2とEsc、行のドラッグと取消しを照合した。日本語では行の初回描画失敗から復旧した。英語2×では `S3 Study.pro` の深い一覧で縦横のスクロールと位置の復帰、浮動Treeの枝の操作、作業用フォルダーのドラッグ取消し・移動・Optionでの複製を確認した。[日英の行](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-proof.KDm7Ux/candidate-rows-en2/) · [日本語の初回復旧](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-proof.KDm7Ux/candidate-rows-ja1/) · [スクロール](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-proof.KDm7Ux/candidate-deep-en2/) · [フォルダー操作](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-proof.KDm7Ux/candidate-folders-en2-retry/)

Sort Treeで並び順を変更して元に戻し、Shift＋F10から `DenseStrips` を `Tree Menu Proof` に改名した。保存したSGPのSHA-256 `3e4d93c613c893fc16c5a65e2b8a0c55e6bc345a3ca26f7a0ec4c87f91026b24` は先行試験と一致し、別プロセスでも新しい名前を表示した。[メニューと保存](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-proof.KDm7Ux/candidate-menu-rename-en2/) · [別起動](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-proof.KDm7Ux/candidate-menu-reopened-en2/)

日本語900 pt・2×で左ドックから29 ptの幅変更、途中のEsc、浮動化、右への再ドックとフォーカス復帰を確認した。共有・独立方式の各12状態で、選択文書、Tree・作業領域の矩形、ガイドの矩形、ドラッグ状態とフォーカスは先行 `bf656441…` と一致した。[共有方式](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-proof.KDm7Ux/dock/shared-geometry.json) · [独立方式](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-proof.KDm7Ux/dock/independent-geometry.json)

標準ReleaseはCTest全160件、比較構成は全159件が通過した。再リンクの実行コードは展開バイナリと一致し、アプリ側73オブジェクトのJUCE描画・組版・画像への直接参照は0件だった。描画専用140オブジェクトのJUCEヘッダー参照も0件。製品の静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-native-docked-project-tree-placement-signed.RGl6jP/)

候補267件と検証資料592件のハッシュ、展開バンドルの署名をCT2000X8の保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-native-docked-project-tree-placement-2026-12-05.tsv)
