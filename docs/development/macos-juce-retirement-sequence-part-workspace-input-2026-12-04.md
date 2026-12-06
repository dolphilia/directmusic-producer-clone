# Sequence Partの追加と子文書の枠入力

横TimelineのAdd Sequence Part(s)はAppKitの独立モーダルで番号・キー・ボタンを受け、Reskiaで枠と状態を描く。作成のたびに対象のTrack Groupを確認し、次の空き番号を提示する。同じ窓で繰り返し追加できる。比較構成には先行のフォームを残した。[追加フォーム](../../apps/desktop/src/editors/SequencePartWindow_mac.mm) · [Timelineの入口と編集履歴](../../apps/desktop/src/editors/Timeline.cpp)

子文書の4 ptの境界と隅をAppKitで判定し、ドラッグの変位を既存の寸法制約へ渡す。共有ビューと独立ビューの両方で見えている最前面の子文書を対象にする。標準の枠から `ResizableBorderComponent` を外し、独立ビューでの `ComponentPeer::setConstrainer` を撤去した。Style・Pattern・Motif・ChordMapの入力欄はAppKitの入力とReskiaの表示を使い、標準から旧ラベル描画とフォーム欄を外した。[AppKitの枠入力](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm) · [子文書の寸法と前面切替](../../apps/desktop/src/appearance/Workspace.cpp) · [共用フォーム](../../apps/desktop/src/editors/StyleEditor.cpp)

署名済み展開候補のarm64実行ファイルは `1f66fd8beebacd949996e5c48c0ab63334cebfbcad6d46697e37421ba9e82b0b`、ZIPは `b3fcadab9216c56f4e1bc5517c862f276d46fcfd2e1e9299b6fcdf7d72a75d1e`。標準Releaseの160件と比較構成159件のCTestが通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-document-resize-signed.1wqsYe/)

## Sequence Part

`Parts Proof.pro` のPChannel 1から追加を開き、使用済みの1を入力するとボタンが無効になり、Returnでも編集されないことを確認した。Escで元のTimelineへ戻り、同じ窓で2と10を順に追加し、次の候補3と11を確認した。Undo 2回で入力一式に戻り、Redo 2回・保存・別起動でPChannel 1、2、10を復元した。追加後のSGPは先行と全バイト一致し、SHA-256は `7c1dc70e0ad45e2fce89e461fbef6bb9c2053a7ca236c5e2126d5cc089bfa820`。[先行の操作](../../local/juce-retirement-dec01/appkit-sequence-part-proof.HNBzph/prior-verified-en2/) · [英語2×](../../local/juce-retirement-dec01/appkit-sequence-part-proof.HNBzph/face-final-en2/) · [日本語1×](../../local/juce-retirement-dec01/appkit-sequence-part-proof.HNBzph/face-final-ja1/)

英語2×の窓位置と350×184 ptの寸法、入力欄と2ボタンのAX座標は先行と一致した。初期表示の257,600画素のうち12,887画素が変化し、入力欄のフォーカス表示と文字の輪郭に差があった。倍率復帰後の同じ状態では74画素が変化し、最大チャンネル差は11だった。英語2×→1×→2×で直前フレームの保持と復帰、日本語1×で初回作成失敗と復帰を確認した。[比較画像とログ](../../local/juce-retirement-dec01/appkit-sequence-part-proof.HNBzph/)

## 子文書の枠入力

英語1280 pt・2×で `DenseStrips` と `Velocity` を重ね、タイトルからの移動、右下からのサイズ変更、最小化・復元・最大化、CloseボタンとCmd+Wを確認した。Closeボタンの右方向座標は、共有・独立の両方で1303→1250 ptに移動している。[共有ビュー](../../local/juce-retirement-dec01/appkit-document-resize-proof.rAo42u/shared-en2/) · [独立ビュー](../../local/juce-retirement-dec01/appkit-document-resize-proof.rAo42u/separate-en2/)

日本語900 pt・1×で独立ビューの重なりと900×582 pxの診断PNGを採り、1×→2×→1×で枠の直前フレームを保持して復旧した。実機のCore Audioで `Velocity` を48 kHzで再生し、ズームと停止を確認した。観測した非無音フレームは30,142で、停止後の最終ブロックのピークと配送欠落・外部コールバック欠落・描画期限超過は各0だった。[日本語の診断・復旧と再生](../../local/juce-retirement-dec01/appkit-document-resize-proof.rAo42u/separate-ja1-retest/)

## Style系のフォーム

先行候補 `d09bd050…` でStyle Tempoを112.00→118.25、Style NameをHeartland Proofへ変更し、Esc、Tab、Undo／Redoと保存を照合した。STPは先行試験と同じ `a901f5010f1f3703051617bed55bb00c9b6e258be9854faa71d4deda0481743b`。候補 `1f66fd8b…` で別起動し、保存値とMotifの48 kHz再生・自然停止を確認した。[編集](../../local/juce-retirement-dec01/appkit-style-label-retirement-proof.8ZvEpx/style-en2/) · [別起動](../../local/juce-retirement-dec01/appkit-style-label-retirement-proof.8ZvEpx/style-final-reopened/)

英語2×のPatternとMotifの名前変更、Esc、Tab、Undo／Redoと保存を照合した。PatternのVariationを無効にしたSTPは先行と同じ `14ce2ba6bcaac2b0541e1a17f97f984015bdcb786560ee62620b584f2e021823`。MotifのSTPも先行と一致し、別起動でAccordion Proofを試聴して48 kHzで64,302の非無音フレームを観測した。停止後の最終ブロックのピークと配送欠落・外部コールバック欠落・描画期限超過は各0だった。[Pattern](../../local/juce-retirement-dec01/appkit-style-label-retirement-proof.8ZvEpx/pattern-edit-final/) · [Motifの編集](../../local/juce-retirement-dec01/appkit-style-label-retirement-proof.8ZvEpx/motif-edit-final/) · [Motifの別起動と試聴](../../local/juce-retirement-dec01/appkit-style-label-retirement-proof.8ZvEpx/motif-reopened-final/)

日本語1×ではChordMapのSignpost、文書の表示と詳細フォームの初回描画失敗から復旧した。名前の取消しと確定、Tab、Cadenceの追加、Undo／Redo、保存・別起動を照合した。保存CDPは先行と同じ `5b700e2c84a2883851ed7dcb0be97fcedfac6883112d4ba7351e4b68279dbef1`。別試行で900×610 pxの診断PNGを確認した。[日本語の入力と復旧](../../local/juce-retirement-dec01/appkit-style-label-retirement-proof.8ZvEpx/chord-details-final/) · [別起動](../../local/juce-retirement-dec01/appkit-style-label-retirement-proof.8ZvEpx/chord-reopened-final/) · [診断](../../local/juce-retirement-dec01/appkit-style-label-retirement-proof.8ZvEpx/chord-ja1/)

## 依存監査

この候補の標準製品オブジェクトで、デスクトップ窓型と `ComponentPeer` の直接参照は0件。`Workspace.cpp` は `ResizableBorderComponent` とJUCE Graphicsの直接参照も0件で、`StyleEditor.cpp` は `traceLegacyPaint` を参照しない。描画専用56オブジェクトにJUCEヘッダーは0件。製品の静的リンクに `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトがあり、アプリ側では `LegacyPaint.cpp` と `ProducerLook.cpp` がGraphicsを直接参照する。既存コントロールと本文用の埋め込みpeerを引き継ぐ。[直接参照とリンクマップ](../../local/juce-retirement-dec01/appkit-document-resize-signed.1wqsYe/linkage/)

3候補の782件と検証資料1,123件をCT2000X8へ保管した。全件のファイルハッシュと3候補の展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-sequence-part-workspace-input-2026-12-04.tsv)
