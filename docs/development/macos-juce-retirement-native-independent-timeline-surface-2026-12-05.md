# 独立子文書の横TimelineをAppKitへ直接配置

2026-12-05。段階3・6b。独立子文書の横TimelineをAppKitの文書外枠へ載せ、Reskiaの描画面と操作を受け取る編集peerを同じ親の下に置いた。共有方式は従来通り編集領域の上で提示する。[文書外枠](../../apps/desktop/src/appearance/AppKitDocumentHost_mac.mm) · [面の配置](../../apps/desktop/src/sequence/SequenceView_mac.mm)

署名ZIPは `26fc7e96751ed110699f9f354f49152421d3ad4438ac72a650d65bdc827da749`。新規展開したarm64実行ファイルは `ef9056c3d610c6b7dbdf08f1756e1755cb868d3fb2903a11bf7b0d62b165032b`。標準ReleaseのCTest 160件と比較構成159件が通過した。再リンクの実行コードは展開候補と一致し、描画専用140オブジェクトのJUCEヘッダー参照は0件。製品の静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-independent-timeline-surface-signed.0qfyUJ/)

`Windows Focus Baseline.pro` で `DenseStrips.sgp` と `Velocity.sgp` の前面切替、移動・サイズ変更、最小化・復元、閉鎖を確認した。英語2×の独立・共有方式と日本語1×の独立方式で操作し、ピッチとMuteのスクロールバーも照合した。英語の独立方式で、重なった2文書の診断PNGは先行候補と全バイト一致した。同条件の画面キャプチャ3枚は同寸で、各4,239,360画素のうち12,347画素に差があり、最大チャンネル差は5だった。[独立](../../local/juce-retirement-dec01/appkit-native-independent-timeline-surface-proof.JEzJ3A/candidate-independent-en2/) · [共有](../../local/juce-retirement-dec01/appkit-native-independent-timeline-surface-proof.JEzJ3A/candidate-shared-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-independent-timeline-surface-proof.JEzJ3A/candidate-independent-ja1/) · [スクロールバー](../../local/juce-retirement-dec01/appkit-native-independent-timeline-surface-proof.JEzJ3A/candidate-scrollbars-en2/)

EV2785の2×で `Vertical Integration.pro` を独立方式で開いた。ビルド停止中に先行 `340baa3d…` と候補を各方向2回ずつ、計8回測った。各試行のスクロール24回とズーム14回が全て反映した。48 kHzの再生は全試行で24,576 tickで自然終了し、経路・外部コールバック・締切の欠落は各0件だった。[操作と計時](../../local/juce-retirement-dec01/appkit-native-independent-timeline-surface-proof.JEzJ3A/timing/comparison.json)

| 入力から画面反映までのp95 | 先行の2試行（ms） | 直接配置候補の2試行（ms） |
| --- | --- | --- |
| 横スクロール | 44.902〜48.333 | 59.978〜69.651 |
| 横ズーム | 60.668〜63.340 | 53.691〜65.615 |
| 縦スクロール | 43.072〜47.465 | 41.399〜41.667 |
| 縦ズーム | 44.911〜67.613 | 36.303〜51.018 |

横スクロールは、画面更新要求を受けた描画が終わってから表示されるまでのp95が34.870〜36.625 msから41.241〜44.342 msに伸びた。候補の横2試行では、1261×687 ptの主更新後に入力ボタンの領域要求がまとまり、1256×474 ptを再描画する例が続いた。JUCEのボタン描画からReskiaの面を再度無効化する経路を追い、状態更新から直接要求する候補を再計測する。[要求から提示の区間](../../local/juce-retirement-dec01/appkit-native-independent-timeline-surface-proof.JEzJ3A/timing/display-stages-summary.json) · [AppKitイベントの区間](../../local/juce-retirement-dec01/appkit-native-independent-timeline-surface-proof.JEzJ3A/timing/appkit-input-summary.json) · [保管台帳](../../local/external-storage/juce-retirement-native-independent-timeline-surface-2026-12-05.tsv)
