# 横Timeline下端のAppKitズーム操作

横Timeline下端のZoom Timeline In／Outは、AppKitのボタンがポインター入力とアクセシビリティを受ける。Reskiaが既存の拡大・縮小記号、ホバー、押下と無効状態を描く。AppKitからそのまま既存のズーム処理を呼び、ズーム後はTimelineにフォーカスを戻す。JUCEのボタンは既存の配置とキーボード経路を仲介する。[AppKit入力](../../apps/desktop/src/appearance/AppKitZoomButtons_mac.mm) · [横Timelineへの接続](../../apps/desktop/src/editors/Timeline.cpp)

文書を前面にしたとき、試作のAppKitボタンが文書のJUCE入力面より下へ回ることをAppKitのヒットテストで確認した。ボタンを対象の文書ビューの上へ並べ、3回のマウス押下がそれぞれAppKitボタンに届くことと、解放後にズーム処理が実行されることを確認した。[重ね順の診断](../../local/juce-retirement-dec01/appkit-timeline-zoom-order-smoke.O9sxcX9p/)

arm64展開候補は `d2ba60bab3ca3b74d7bf6f58c9d838ad27e22e8f1e750a0734e93d1fd874549d`、ZIPは `b31df629803bad42728de7697baf106be54e5b158d97d8d7e2ac41c67b90202f`。標準160件と比較159件のCTestが通過した。再リンクの実行コードは展開候補と一致し、描画専用47オブジェクトのJUCEヘッダー参照は0件だった。標準の最終リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補とCTest](../../local/juce-retirement-dec01/appkit-timeline-footer-final-signed.V7yc94/) · [リンク監査](../../local/juce-retirement-dec01/appkit-timeline-footer-audit.KGSOtr5I/linkage/summary.json)

同じEV2785の2×で、先行 `d1a4adb2…` と候補を各2回計測した。両候補で横Timeline下端の専用ボタンを指定し、Workspaceツールバーのズームを使った先行計測とは操作入口を区別した。各試行でスクロール24回とズーム14回を捕捉し、48 kHz再生の経路・外部コールバックの欠落と描画期限超過は0件だった。操作前後の素材のハッシュも一致した。[実行順・表示・音声](../../local/juce-retirement-dec01/appkit-timeline-footer-final-proof.ECMH0Une/comparison.json) · [入力と処理の区間](../../local/juce-retirement-dec01/appkit-timeline-footer-final-proof.ECMH0Une/event-receive.json)

| 下端のズームの区間 | 先行p95（ms） | 候補p95（ms） |
| --- | ---: | ---: |
| AppKitが受信→ズーム処理開始 | 0.734–5.589 | 0.081–0.144 |
| 入力送出→画面フレームの変化 | 111.352–115.810 | 90.334–101.146 |
| 描画・提示の終了→画面フレームの変化 | 59.479–60.945 | 62.429–65.120 |

WorkspaceツールバーのZoom In／Outは横・縦TimelineとWave／DLSで共用する独立した入力経路なので、同じコマンドへAppKitから直接届ける変更を別途照合する。

候補253件と計測資料488件をCT2000X8へ保管し、全ファイルのハッシュと展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-timeline-footer-input-2026-12-04.tsv)
