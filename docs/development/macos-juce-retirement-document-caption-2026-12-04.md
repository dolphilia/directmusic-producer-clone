# 子文書のタイトル入力

共有・独立ビューの子文書で、タイトルのクリック、ドラッグとダブルクリックを枠と同じAppKit入力へ移した。重なった文書では入力位置の最前面を確認し、移動と最大化を既存の文書管理へ渡す。文書内の編集、タイトル右側の3ボタン、寸法制約を引き継いだ。[AppKit入力](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm) · [文書の選択と寸法](../../apps/desktop/src/appearance/Workspace.cpp)

署名済み展開候補のarm64実行ファイルは `75ac14cdb94f33beb28b9d88bd61e20c77332f47b321ae0c86dd7042fe90c228`、ZIPは `5130415aada22655f526cc9508e8c350a7228454af965c3e0cf7652dbf415716`。標準Releaseの160件と比較構成159件のCTestが通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-document-caption-signed.yIZpaz/)

英語1280 pt・2×の共有・独立ビューで `DenseStrips` をタイトルから37 pt右・58 pt下へ移動した。右下を53 pt左・43 pt上へドラッグした後、タイトルのダブルクリックで最大化し、復元後の位置と寸法をAXで照合した。`Velocity` を重ね、最小化・復元、閉じるボタン、Cmd+W、Close Allを確認した。[共有](../../local/juce-retirement-dec01/appkit-document-caption-proof.pFDP0i/shared-en2/) · [独立](../../local/juce-retirement-dec01/appkit-document-caption-proof.pFDP0i/separate-en2/)

日本語900 pt・1×の独立ビューで900×582 pxの診断PNGと、1×→2×→1×における直前フレーム保持・復旧を確認した。`Velocity` を実機のCore Audioで48 kHz再生中にズームした。非無音30,142フレームを観測し、停止後のピーク、配送欠落、外部コールバック欠落、描画期限超過は各0だった。[日本語の診断・復旧と再生](../../local/juce-retirement-dec01/appkit-document-caption-proof.pFDP0i/separate-ja1/)

標準の `Workspace::Window` からマウスダウン、ドラッグ、リリース、ダブルクリックのJUCEハンドラーを外した。枠用のAppKitオブジェクトのJUCEシンボルは0件。製品の静的リンクに `juce_graphics` 18・`juce_gui_basics` 5オブジェクトがある。[入力とリンク監査](../../local/juce-retirement-dec01/appkit-document-caption-signed.yIZpaz/linkage/)

候補265件と検証資料226件をCT2000X8へ保管し、全件のファイルハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-document-caption-2026-12-04.tsv)
