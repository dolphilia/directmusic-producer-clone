# 作業領域の文書管理からMultiDocumentPanelを撤去

標準Releaseの `Workspace` は、開いた文書、現在の文書、最小化・最大化、確認付きの閉鎖を製品側で管理する。通常の共用AppKit peerと独立AppKitビューを同じ文書管理へ接続した。通常表示では子窓の影と覆われた領域のクリップを引き継いだ。子窓の `DocumentWindow` とコンポーネントによる編集入力は後続の撤去対象。比較構成は `MultiDocumentPanel` を維持する。[作業領域の実装](../../apps/desktop/src/appearance/Workspace.cpp) · [重ね順とクリップ](../../apps/desktop/src/appearance/NativeEditorCanvas.h)

arm64展開候補の実行ファイルは `df420d8c327cd3a2f6cb5dba2891be6246a93a6a36a5c1a93459b84be4a6e8c8`、ZIPは `9d4eb01122811bfea96b76ba8d9e1059625f8bcec936c93661044d2f356b5037`。標準ReleaseのCTest 160件と比較構成159件が通過した。標準の製品オブジェクトに `MultiDocumentPanel` の直接参照は0件。比較構成では `Workspace.cpp` と `ProducerLook.cpp` に参照がある。標準の再リンク実行コードは展開候補と一致し、静的リンクに `juce_graphics` 18入力、`juce_gui_basics` 5入力が残る。[署名候補](../../local/juce-retirement-dec01/appkit-workspace-managed-focus-signed.eTD52j/) · [製品オブジェクトの依存](../../local/juce-retirement-dec01/appkit-workspace-managed-focus-signed.eTD52j/linkage/workspace-imports.json)

`Windows Focus Baseline.pro` のDenseStripsとVelocityで、移動、前面切替、最小化・復元、最大化・復元、全閉鎖を照合した。英語2×の通常・独立方式とも先行と同じ位置・寸法だった。作業領域各3,064,416画素のうち、8状態の最大差は通常2,098画素・4階調、独立1,919画素・4階調。日本語900 pt・1×で診断PNGと倍率往復、英語で初回描画失敗からの復旧を確認した。48 kHzの再生中のズームとStopを照合し、期限超過と外部コールバック欠落は0件だった。[画素計測](../../local/juce-retirement-dec01/appkit-workspace-managed-documents-proof.bmy7dEWA/final-workspace-region-pixels.txt) · [英語と再生](../../local/juce-retirement-dec01/appkit-workspace-managed-documents-proof.bmy7dEWA/focus-en2/) · [独立ビュー](../../local/juce-retirement-dec01/appkit-workspace-managed-documents-proof.bmy7dEWA/focus-separate-en2/) · [日本語と倍率往復](../../local/juce-retirement-dec01/appkit-workspace-managed-documents-proof.bmy7dEWA/focus-ja1/) · [初回復旧](../../local/juce-retirement-dec01/appkit-workspace-managed-documents-proof.bmy7dEWA/focus-initial-en2/)

独立ビューの `Vertical Integration.pro` で先行 `7a8c6390…` と移行候補を4試行ずつ比較した。どの試行でもスクロール24回とズーム14回が画面に反映された。48 kHz再生の外部コールバック欠落、期限超過、ルーティング欠落は各0件。下表は入力から画面反映までのp95で、各条件の2試行の範囲を示す。横スクロールの数msの増加は次の提示変更でも追跡する。[操作と音声の集計](../../local/juce-retirement-dec01/appkit-workspace-managed-documents-proof.bmy7dEWA/timing/comparison.json) · [描画・提示の区間別集計](../../local/juce-retirement-dec01/appkit-workspace-managed-documents-proof.bmy7dEWA/timing/display-stages.json) · [AppKit受信からの区間別集計](../../local/juce-retirement-dec01/appkit-workspace-managed-documents-proof.bmy7dEWA/timing/event-receive.json)

| 向きと操作 | 先行（ms） | 候補（ms） |
| --- | ---: | ---: |
| 横スクロール | 79.3–82.2 | 84.7–85.4 |
| 横ズーム | 88.7–104.6 | 90.2–109.9 |
| 縦スクロール | 57.2–68.0 | 58.1–58.4 |
| 縦ズーム | 94.5–107.6 | 85.6–94.3 |

候補264ファイルと資料1,470ファイルをCT2000X8へ保管し、SHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-workspace-managed-focus-2026-12-04.tsv)
