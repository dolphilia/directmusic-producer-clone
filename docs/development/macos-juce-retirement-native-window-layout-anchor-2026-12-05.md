# ドックと作業領域の配置をAppKit主窓へ移行

2026-12-05。段階6b。AppKitの主窓に左上原点の配置用ビューを設け、ドックされた11本のツールバーと最小化帯を同じ座標から配置した。独立子文書をクリップする作業領域の矩形と、子文書の外枠を扱うイベント監視の所属ウィンドウもここから求める。共有子文書の背面・外枠と両方式の編集本体は、引き続き既存の埋め込みpeerとコンポーネントの配置を使う。[AppKitの配置](../../apps/desktop/src/appearance/NativeAppKitWindow_mac.mm) · [主窓のレイアウト](../../apps/desktop/src/Main.cpp) · [作業領域への接続](../../apps/desktop/src/appearance/Workspace.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `bf656441d9ca8f2290e72bb245574091368d85fe9b2b0ef5991673ad623d39d5` |
| 署名済みZIP | `0ef7d0d39b1c4fd028fc432aace8ab62bedb77e4788442d9698e91cdeec6fdac` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

最初の移行候補 `ad65594e…` では、日本語1×で主窓を900 ptに縮めたとき、New FilesのAX矩形が `(51,−102,0,0)` になり、取っ手をドラッグできなかった。同じ操作の先行 `fd37e0fb…` は `(51,76,20,24)` だった。AppKitのリサイズ中は子の配置が窓のデリゲートより先に実行されるため、修正候補は配置の直前にもコンテンツ領域からビューの矩形を同期する。修正後、先行と同じ矩形でツールバーの初回描画失敗から復旧し、ドラッグ中のEsc、浮動化、再ドックと別起動を確認した。[再現](../../local/juce-retirement-dec01/appkit-native-docked-toolbar-anchor-proof.Q6hwer/dock-failure-ja1-retry/) · [先行](../../local/juce-retirement-dec01/appkit-native-docked-toolbar-anchor-proof.Q6hwer/dock-reference-failure-ja1/) · [修正後](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/drag-failure-ja1/)

`Windows Focus Baseline.pro` の英語2×で `DenseStrips` を開き、全11本をドックして操作項目のAX種別・位置・寸法を採取した。先行と修正候補で一致した。Standardと独立子文書表示中のTransportをそれぞれ浮動化し、Esc、再ドック、別起動を照合した。各試行でProjectのファイルは全バイト一致した。[11本の座標](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/fixed-all-toolbar-positions/geometry.json) · [Standard](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/drag-standard-en2/) · [Transport](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/drag-transport-independent-en2/)

英語2×の共有・独立方式と日本語1×の独立方式で、`DenseStrips` と `Velocity` の前面切替、移動、最小化・最大化と復元を確認した。英語2×の両方式で重なった状態を画面と診断PNGに採取し、独立方式の横・縦スクロールバーも実際に操作した。[共有方式](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/candidate-shared-en2/) · [独立方式](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/candidate-independent-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/candidate-independent-ja1/) · [スクロールバー](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/candidate-scrollbars-en2/)

英語2×の共有方式と、日本語1×の独立方式で7文書を最小化した。AXの横スクロールバーは1096×17 ptと716×17 pt。ホイール、矢印長押し、つまみ、AXの増減と値指定、枠外での取消し、AXでの復元と閉鎖を確認した。日本語で最小化の帯の初回描画失敗からも復旧し、両試行で作業コピーは全バイト一致した。[英語の最小化帯](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/candidate-minimised-shared-en2/) · [日本語の最小化帯と復旧](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-proof.HilxAf/candidate-minimised-ja1/)

標準Releaseは全160件、比較構成は全159件のCTestが通過した。再リンクの `__TEXT,__text` は展開候補と一致した。Reskia描画専用140オブジェクトのJUCEヘッダー参照と、標準のアプリ側73オブジェクトのJUCE描画・組版・画像への直接参照は各0件。`juce_graphics` 18入力と `juce_gui_basics` 5入力が製品に静的リンクされる。[候補と監査](../../local/juce-retirement-dec01/appkit-native-window-layout-anchor-signed.WaNILU/)

候補267件と検証資料563件をCT2000X8へ保管した。ファイルのSHA-256と展開バンドルの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-window-layout-anchor-2026-12-05.tsv)
