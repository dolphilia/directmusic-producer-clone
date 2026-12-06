# Add/Remove Container Filesの3一覧と入力からJUCE peerを撤去

独立Container、Script Content、Segment LinksのAdd/Remove Filesを、共用AppKitモーダル窓に移した。AppKitが選択、Sort By、ボタンとAXを提示し、Reskiaが3一覧とフォームを描く。追加・削除・整列・Resetと確定前の文書リビジョン検証は、標準・比較構成で同じ編集処理を使う。[AppKit窓](../../apps/desktop/src/editors/ContainerFilesWindow_mac.mm) · [文書編集と3入口](../../apps/desktop/src/editors/ObjectGraphEditor.cpp)

署名済みarm64実行ファイルのSHA-256は `197360857e641677e2e9f1ea78393935537770d8d4d71c3405c0a22b1c03f35c`、ZIPは `05055094ca9319b42449bbd720f400072d4ec9e0a4439be04b9f2208f3cc48d8`。標準160件と比較159件のCTestが通過した。描画専用63オブジェクトのJUCEヘッダー参照は0件で、リンクには `juce_graphics` 18件と `juce_gui_basics` 5件が残る。[署名・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-designer-notice-controls-signed.oq3XBk/)

`Script Audition Proof.pro` の `Runtime Set.cop` で、Sort ByのName／Type／SizeとEsc、Embed／Referenceの追加・削除、Reset、ReturnとEsc、保存・Undo／Redoと別起動を確認した。英語2×では初期・移動・別起動の窓位置が先行 `ad674a1c…` と一致した。初期・Sort By変更・EmbedとReference追加・Reset・移動・別起動の880×414 ptは各1,457,280画素すべて一致した。保存したCOPは先行と同じ `7bab0cfcd04e092961e8d7e42a923ec210dd0ba9bd5df95099c05d8441832aef`。Undoで入力COPに戻りRedoで同じ内容を復元した。日本語1×では初回障害から復旧し、英語2×でSort Byの診断PNGを採取した。[画像・窓位置とハッシュ](../../local/juce-retirement-dec01/appkit-container-files-aligned-proof.KeuPNs/)

先行する同実装の候補 `8aa8ee6f…` で、Script ContentとSegment LinksそれぞれのSort By・取消し後にProject一式を保持した。英語の2×→1×→2×で描画障害から復旧し、本文の診断PNGは1,760×828 pxだった。候補と検証資料をCT2000X8へ保管し、全ファイルのハッシュと展開後の署名を検証した。[3入口・倍率変更・本文診断](../../local/juce-retirement-dec01/appkit-container-files-window-proof.tY7sAT/) · [保管台帳](../../local/external-storage/juce-retirement-container-files-appkit-window-2026-12-04.tsv)
