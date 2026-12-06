# 独立子窓の背景をAppKitへ移行

独立したAppKitビューを使う子窓の背景を、JUCEの `Graphics::fillAll` から、埋め込みビューのsRGB背景へ移した。共有方式は既存のReskiaの背景を使う。子窓の座標、クリップ、タイトル、内容、書類の前後切替を同じ操作で照合した。[作業領域と子窓](../../apps/desktop/src/appearance/Workspace.cpp) · [独立ビューの背景](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm)

署名済み展開候補のarm64実行ファイルは `8ca6bfdf32494bb4cc045e4c37a2e2dce559f4015452fc6567795af4033ad6c8`、ZIPは `7d6e7b579c92a91be045ff027f629624a37580d7394341fa4b90775803c05ab4`。標準Releaseの160件と比較構成の159件のCTestが通過した。再リンクと展開候補の実行コードは一致した。標準の `Workspace.cpp` からJUCE Graphicsへの直接参照がなくなり、参照する製品側のコンパイル単位は `LegacyPaint.cpp` と `ProducerLook.cpp` の2件になった。描画専用55オブジェクトのJUCEヘッダー参照は0件。製品リンクは `juce_graphics` 18入力、`juce_gui_basics` 5入力だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-document-background-signed.6Qq6wK/) · [リンク集計](../../local/juce-retirement-dec01/appkit-document-background-signed.6Qq6wK/linkage/linkage/summary.json)

`Windows Focus Baseline.pro` のDenseStripsとVelocityを開いた。英語2×の独立方式と共有方式で移動、リサイズ、重なり、最小化、復元、最大化、ボタンとCommand＋Wによる閉鎖、Close Allを照合し、入力を全バイト保持した。独立方式の候補で演奏中にズームし、48 kHzのCore Audio callbackの37,644非ゼロフレームと停止後の最終ブロックのピーク0を確認した。期限超過・外部callback欠落・ルーティング欠落は0件。日本語900 pt・1×の診断は900×582 pxで、同じEV2785で倍率変更時の描画失敗から復旧した。[独立方式と再生](../../local/juce-retirement-dec01/appkit-document-background-proof.IkmWha/candidate-separate-en2/) · [共有方式](../../local/juce-retirement-dec01/appkit-document-background-proof.IkmWha/candidate-shared-en2/) · [日本語の診断と復旧](../../local/juce-retirement-dec01/appkit-document-background-proof.IkmWha/candidate-separate-ja1/)

先行候補と独立方式の子窓を比較した8状態では、各4,239,360画素中最大12,332画素が変わり、RGBの最大差は4階調だった。Close Allの直後は先行のElapsedが0、候補は再生後の1.493秒だった。ステータス行より上の3,712,000画素では最大差が4階調だった。[画素の比較](../../local/juce-retirement-dec01/appkit-document-background-proof.IkmWha/separate-pixels.txt) · [ステータス行より上の比較](../../local/juce-retirement-dec01/appkit-document-background-proof.IkmWha/empty-above-status-pixels.txt)

候補264件と検証資料276件をCT2000X8へ保管し、全件のハッシュと展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-document-background-2026-12-04.tsv)
