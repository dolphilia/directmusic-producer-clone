# 独立子文書のフォーカスをAppKitへ接続する

2026-12-05、段階6b。標準版のAppKit主窓で最初のレスポンダーが変わると、独立子文書のホストから所属文書を選ぶ。独立方式の各子文書はJUCEのグローバルフォーカス通知の登録を外した。共有方式では文書内のフォーカスの通知を既存の共用入力から受け取る。[AppKit窓のフォーカス](../../apps/desktop/src/appearance/NativeAppKitWindow_mac.mm) · [独立文書の判定](../../apps/desktop/src/appearance/Workspace.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `a06a731c2401a79ec51c4dd46dc15bbd5bd31fe23874cf50c71190299e349b84` |
| 署名済みZIP | `772ccfcb2280296a126b0e4aa85bcb6b32bb6195b83b9c7b352a9d26bd16dba5` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `38e70e994c0121e3ab8a690f8db585500db508e01434b4b41a0aa0489cdfed83` |

英語2×の両方式で、2文書のリサイズ、Control＋Tab、最小化と復元、Command＋WとCommand＋Eを確認した。独立文書からF1でHelpを開き、閉鎖後に戻ることを照合した。独立方式のScript Routine Propertiesは移動・リサイズ、Esc、描画失敗からの復旧、位置の別起動復元を確認した。日本語1×の主窓で全画面・最小化・別起動、英語2×の両方式でSequence・Muteの上下ボタンとつまみを再確認した。[ウィンドウ、フォーカス、スクロールの操作記録](../../local/juce-retirement-dec01/appkit-native-editor-responder-proof.gT20v1/)

両方式の48 kHz再生中にズームし、外部callback欠落、期限超過、ルーティング欠落、停止後のピークは各0だった。独立方式でTreeからのWave配置、Undo、Redo、別起動を行い、保存SGPは先行と一致した。標準ReleaseのCTest全160件と比較構成の全159件が通過。製品側74オブジェクトの描画・文字・画像の監査対象への直接参照と、描画ライブラリ140オブジェクトのJUCEヘッダー依存は0件。候補267ファイルと操作記録419ファイルのSHA-256と署名を確認し、CT2000X8へ保管した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-editor-responder-signed.e4Ar0L/) · [アーカイブ台帳](../../local/external-storage/juce-retirement-native-editor-responder-2026-12-05.tsv)

## Timelineの可視更新

同じ `Vertical Integration.pro` と入力順で、作業領域の管理を分離した先行 `cd38ad20…` と比較した。共有方式の最初の8試行ではズームは各14回が反映した。候補の縦スクロール1試行で24入力のうち2件にAppKitの受信記録がなく、画面反映は22回だった。残り7試行のスクロールは各24回が反映した。[初回の計時](../../local/juce-retirement-dec01/appkit-editor-responder-shared-timing.rwMJwR/comparison.json) · [AppKitの受信記録](../../local/juce-retirement-dec01/appkit-editor-responder-shared-timing.rwMJwR/candidate-vertical-direct-a/scroll-appkit-receive.json)

共有の縦表示を候補・先行で各1回追加計測した。スクロール24回、ズーム14回が両方で反映し、3種類の音声欠落は0件だった。可視更新p95は先行／候補の順に、スクロール41.931／39.578 ms、ズーム54.569／44.149 msだった。[共有の縦表示の追加計時](../../local/juce-retirement-dec01/appkit-editor-responder-shared-timing.rwMJwR/vertical-retry.json)

独立方式の8試行はスクロール24回、ズーム14回がそれぞれ反映した。共有の追加計測を含む18試行すべてで、48 kHz再生の外部callback欠落、期限超過、ルーティング欠落は0件だった。[独立方式の計時](../../local/juce-retirement-dec01/appkit-editor-responder-independent-timing.9rtyGH/comparison.json)

| 方式と向き | スクロールp95（先行 → 候補、ms） | ズームp95（先行 → 候補、ms） |
| --- | --- | --- |
| 共有・横 | 38.110–40.875 → 44.652–46.762 | 44.797–59.961 → 45.096–52.409 |
| 共有・縦 | 40.587–42.558 → 38.948–53.821 | 45.432–54.569 → 37.418–44.149 |
| 独立・横 | 43.460–49.044 → 47.917–51.373 | 61.520–145.407 → 63.043–72.397 |
| 独立・縦 | 46.727–47.443 → 39.420–43.986 | 37.317–48.188 → 40.644–44.540 |

共有・縦の範囲には、最初の22入力の試行と追加計測を含む。独立・横の先行で145.407 msだったズーム試行では、入力からハンドラーまでが117.077 ms、描画処理そのものが4.644 msだった。両方式の全試行で専用面の描画処理は4.507–6.366 ms、提示処理は0.733–1.564 msだった。画面への可視化、描画領域とともに工程別の計時を保管した。[共有の工程別データ](../../local/juce-retirement-dec01/appkit-editor-responder-shared-timing.rwMJwR/display-stages-summary.json) · [独立の工程別データ](../../local/juce-retirement-dec01/appkit-editor-responder-independent-timing.9rtyGH/display-stages-summary.json) · [計時アーカイブの台帳](../../local/external-storage/juce-retirement-native-editor-responder-timing-2026-12-05.tsv)
