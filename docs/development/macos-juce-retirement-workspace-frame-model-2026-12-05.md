# 共有子文書の外枠を編集本体から分離

2026-12-05。段階6b。標準の `Workspace::Window` からJUCEのコンポーネントを外した。共有方式で編集本体をWorkspaceへ直接配置し、外枠の矩形、重ね順、移動・リサイズ、最小化・最大化を文書管理側で保持する。Reskiaの外枠と背面、AppKitのタイトル入力とボタンは同じ矩形から配置する。編集中のサーフェスは前面の子窓の外枠まで含めてクリップする。独立方式は編集本体をAppKitの外枠に載せる経路を使う。共有の主窓peerと独立文書の編集peerは次の対象とする。[作業領域の実装](../../apps/desktop/src/appearance/Workspace.cpp) · [編集面のクリップ](../../apps/desktop/src/appearance/NativeEditorCanvas.h)

署名ZIPは `7cbcc5254620abece3ecc6657c3ac6474307708f6bb0ed05da8317ed673594aa`。新規展開したarm64実行ファイルは `9f432b30a511da51845fc4c710cb80d9663bc2e9fb5c2d0dc8bcc1c5e2626848`。標準Release全160件と比較構成全159件のCTestが通過した。再リンクの実行コードは展開候補と一致した。描画専用109オブジェクトのJUCEヘッダー参照は0件。標準のリンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補・署名・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-workspace-frame-model-signed.idgjDi/)

`DenseStrips` と `Velocity` を英語2×で開き、重ね順、移動、リサイズ、最小化と最大化、復元、ボタンとCommand＋Wによる閉鎖、48 kHz再生中のズームと停止を照合した。共有方式のタイトルボタンは、非活性、移動、最大化、復元と閉鎖後のAX矩形と有効状態が先行 `f4342edd…` と一致した。独立方式でも同じ操作を再試験した。日本語1×で倍率往復中の前フレーム保持、英語2×で初回失敗時のAppKit状態表示と再描画を記録した。[先行の共有方式](../../local/juce-retirement-dec01/appkit-workspace-frame-model-proof.plykAx/reference-shared-en2/) · [共有方式](../../local/juce-retirement-dec01/appkit-workspace-frame-model-proof.plykAx/candidate-shared-en2/) · [独立方式](../../local/juce-retirement-dec01/appkit-workspace-frame-model-proof.plykAx/candidate-separate-en2/) · [倍率往復](../../local/juce-retirement-dec01/appkit-workspace-frame-model-proof.plykAx/candidate-shared-ja1/) · [初回復旧](../../local/juce-retirement-dec01/appkit-workspace-frame-model-proof.plykAx/candidate-shared-initial-en2/)

## 共有方式の横縦Timeline

EV2785の2×と `Vertical Integration.pro` を使い、ビルドを止めて先行 `f4342edd…` と候補を横・縦各2回、計8回比較した。各試行でスクロール24回とズーム14回が画面に反映した。48 kHz再生で非ゼロ出力を記録し、24,576 tickで自然終了した。外部コールバック欠落、期限超過、ルーティング欠落は各0件だった。[操作・画面反映と音声](../../local/juce-retirement-dec01/appkit-workspace-frame-model-proof.plykAx/timing/comparison.json)

| 入力から画面反映までのp95 | 先行の2試行（ms） | 移行候補の2試行（ms） |
| --- | --- | --- |
| 横スクロール | 47.243〜56.622 | 41.721〜46.697 |
| 横ズーム | 55.387〜58.653 | 58.863〜61.049 |
| 縦スクロール | 45.294〜50.437 | 38.090〜48.432 |
| 縦ズーム | 37.852〜46.034 | 47.267〜60.478 |

縦ズームの提示から画面反映までのp95は先行24.489〜27.101 ms、候補27.063〜27.611 msだった。候補の2試行で全体の差が大きかった区間は全体更新の要求から描画開始までで、5.214 msと20.579 msだった。横・縦のズーム時間は統合候補でも追跡する。[描画・提示の区間](../../local/juce-retirement-dec01/appkit-workspace-frame-model-proof.plykAx/timing/display-stages.json) · [外部保管台帳](../../local/external-storage/juce-retirement-workspace-frame-model-2026-12-05.tsv)
