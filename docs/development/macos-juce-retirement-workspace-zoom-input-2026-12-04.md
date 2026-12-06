# WorkspaceツールバーのAppKitズーム入力

WorkspaceツールバーのZoom In／Outで、AppKitがポインター、押下状態、ツールチップ、アクセシビリティを扱う。既存のReskia面がアイコンを描き、AppKitボタンが共用コマンドを直接呼ぶ。コマンドから横・縦Timeline、独立Wave、DLS Wave Poolへ振り分ける既存処理を共用する。JUCEはコマンドの有効状態とキーボード操作の仲介を続ける。[Workspaceツールバーへの接続](../../apps/desktop/src/Main.cpp) · [AppKitのボタン](../../apps/desktop/src/appearance/AppKitZoomButtons_mac.mm)

arm64展開候補は `5342e885933c09df6c74f668c2ea013a1801c467fc1df69fc46e6bcfc5e444ec`、ZIPは `ffec0913982cfef17e9b098305e259a16b962869f48c1d785bb48730818a30e6`。標準160件と比較159件のCTestが通過した。再リンクは展開候補と一致し、描画専用47オブジェクトのJUCEヘッダー参照は0件。最終リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補とCTest](../../local/juce-retirement-dec01/appkit-workspace-zoom-input-signed.FE554x/) · [リンク監査](../../local/juce-retirement-dec01/appkit-workspace-zoom-input-audit.5pPILgme/linkage/summary.json)

英語2×で横・縦Timelineから3回ずつズーム処理を呼び、通常のツールバーと浮動Workspace ToolbarのAXから各ボタンを確認した。浮動後の拡大・縮小も処理に届いた。独立WaveとDLS Wave PoolではツールバーのZoom Inを2回実行し、拡大後の横スクロールが有効になり、各素材のハッシュが一致した。[横と縦の初期試験](../../local/juce-retirement-dec01/appkit-workspace-zoom-input-smoke.vRrhx24P/) · [浮動](../../local/juce-retirement-dec01/appkit-workspace-zoom-input-floating.luqByE64/) · [WaveとDLS](../../local/juce-retirement-dec01/appkit-workspace-zoom-wave-check.ASZqoYSF/)

横Timeline下端だけを移した先行 `d2ba60ba…` と候補で、Workspaceツールバーを使って横と縦を各4試行した。横は先行→候補→候補→先行、縦は候補→先行→先行→候補。ビルド停止中のEV2785の2×で各試行の前後に別の製品プロセスがいないことを確認した。全8試行でスクロール24回とズーム14回を捕捉し、48 kHzで24,576 tickの自然終了まで音声の経路・コールバック欠落と描画期限超過は0件。入力素材のハッシュも一致した。[実行順と全試行](../../local/juce-retirement-dec01/appkit-workspace-zoom-input-proof.5XD59yfF/comparison.json) · [AppKit受信時刻](../../local/juce-retirement-dec01/appkit-workspace-zoom-input-proof.5XD59yfF/event-receive.json)

| 操作 | 先行の入力→画面反映 p95（ms） | 候補の入力→画面反映 p95（ms） |
| --- | ---: | ---: |
| 横スクロール | 83.440–94.194 | 74.487–95.787 |
| 横ズーム | 147.053–173.221 | 107.669–108.939 |
| 縦スクロール | 62.604–64.246 | 52.592–60.968 |
| 縦ズーム | 119.600–121.188 | 81.344–93.170 |

ズームのAppKit受信から処理開始までのp95は横6.559–40.324 msから0.126–0.186 ms、縦6.931–17.951 msから0.113–0.200 msに短縮した。画面表示までには描画・提示後の待ちも観測しており、統合候補で同条件を再試験する。[処理・描画・画面の対応](../../local/juce-retirement-dec01/appkit-workspace-zoom-input-proof.5XD59yfF/display-stages.json)

候補253件と、浮動・Wave／DLS・再リンク監査を含む試験資料1,104件をCT2000X8へ保管し、ハッシュと展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-workspace-zoom-input-2026-12-04.tsv)
