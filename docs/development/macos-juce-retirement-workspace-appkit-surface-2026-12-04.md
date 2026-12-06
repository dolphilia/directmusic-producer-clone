# 作業領域のAppKit面をJUCE非依存の描画ターゲットに移行

標準Releaseの `AppKitWorkspaceView` は、作業領域と子文書を収めるAppKitビュー、ドラッグの重ね合わせ、画面上の範囲を扱う。WorkspaceとProducerLookから渡す値をネイティブビューのハンドルと製品の論理矩形に絞り、この実装を描画専用ターゲット `producer_sequence_raster` に移した。文書の選択と編集コンポーネントへの接続はWorkspaceが管理する。[AppKit面の実装](../../apps/desktop/src/appearance/AppKitWorkspaceView_mac.mm) · [ビルド定義](../../apps/desktop/CMakeLists.txt) · [前段の文書管理](macos-juce-retirement-workspace-document-management-2026-12-04.md)

Transition Optionsと共通のarm64展開候補 `d852687fced9cf7a490760368864310687c54b64d42477bb60da4a35dcf45279` を使った。標準ReleaseのCTest 160件、比較構成159件が通過した。描画専用ターゲットの50オブジェクトにJUCEヘッダー参照は0件。標準の製品オブジェクトに `MultiDocumentPanel` の直接参照は0件。再リンクの実行コードは展開候補と一致し、静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[共通候補とZIP](macos-juce-retirement-transition-options-appkit-window-2026-12-04.md) · [リンク監査](../../local/juce-retirement-dec01/appkit-transition-options-accessibility-signed.Z9syU5/linkage/linkage/summary.json) · [製品オブジェクトの依存](../../local/juce-retirement-dec01/appkit-transition-options-accessibility-signed.Z9syU5/linkage/workspace-imports.json)

`Windows Focus Baseline.pro` のDenseStripsとVelocityを使い、英語2×で共有peerと独立AppKitビューをそれぞれ確認した。子窓の移動・前面切替、最小化と復元、最大化と復元、全閉鎖の8状態で窓の位置・寸法は先行 `df420d8c…` と一致した。作業領域各3,064,416画素のうち、最大差は共有2,016画素、独立1,922画素で、最大4階調だった。独立方式でTransportツールバーの浮動化と作業領域をまたぐドラッグ、再ドックを確認した。日本語900 pt・1×の診断PNGと2×への往復では、背景のリサイズ障害から復旧した。別試行の48 kHz再生中のズームとStopでも期限超過・外部callback欠落・ルーティング欠落は0件だった。[画素計測](../../local/juce-retirement-dec01/appkit-transition-options-modal-proof.DBI62L5S/workspace/region-pixels.txt) · [通常表示](../../local/juce-retirement-dec01/appkit-transition-options-modal-proof.DBI62L5S/workspace/shared-en2/) · [独立ビューと再生](../../local/juce-retirement-dec01/appkit-transition-options-modal-proof.DBI62L5S/workspace/separate-en2/) · [ドラッグと再ドック](../../local/juce-retirement-dec01/appkit-transition-options-modal-proof.DBI62L5S/workspace/dock-drag-en2/) · [日本語と復旧](../../local/juce-retirement-dec01/appkit-transition-options-modal-proof.DBI62L5S/workspace/separate-ja1/)

英語2×の独立方式で `Vertical Integration.pro` の横・縦Timelineを同じ操作列で先行、候補各4試行測った。各試行でスクロール24回とズーム14回が反映され、48 kHzの期限超過・外部callback欠落・ルーティング欠落は0件だった。横ズームの最も遅い試行150.1 msでは、入力送信からAppKit受信までのp95が46.6 ms、AppKit受信から全体更新要求までが0.242 ms、提示から画面反映までが94.4 msだった。横方向の時間差を統合候補の再試験へ引き継ぐ。[操作と音声の集計](../../local/juce-retirement-dec01/appkit-transition-options-modal-proof.DBI62L5S/workspace/timing/comparison.json) · [描画と提示の区間別集計](../../local/juce-retirement-dec01/appkit-transition-options-modal-proof.DBI62L5S/workspace/timing/display-stages.json) · [入力受信の区間別集計](../../local/juce-retirement-dec01/appkit-transition-options-modal-proof.DBI62L5S/workspace/timing/event-receive.json)

| 向きと操作 | 先行p95（ms） | 候補p95（ms） |
| --- | ---: | ---: |
| 横スクロール | 73.2–75.1 | 81.3–85.4 |
| 横ズーム | 101.2–107.3 | 102.1–150.1 |
| 縦スクロール | 55.0–65.2 | 55.7–62.0 |
| 縦ズーム | 84.9–111.3 | 83.8–101.0 |

候補と資料はTransition Optionsの検証とともにCT2000X8に保管した。[保管台帳](../../local/external-storage/juce-retirement-transition-workspace-appkit-2026-12-04.tsv)
