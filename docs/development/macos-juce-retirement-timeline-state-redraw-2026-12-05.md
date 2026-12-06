# 横Timelineの更新を操作状態から要求

2026-12-05。段階3・6b。横Timelineのルーラー、トラック選択、Sequence／Patternのヘッダー、Wave、MuteとCompose Chordsは、操作状態・フォーカス・有効状態が変わったときにReskiaの面を更新する。独立子文書で同じ面を再描画していたJUCEのボタン描画からの更新要求を外した。[Timelineの入力と描画](../../apps/desktop/src/editors/Timeline.cpp) · [先行の追加描画](macos-juce-retirement-native-independent-timeline-surface-2026-12-05.md)

署名ZIPは `1a7e4fae0d4f217913b59a6681d8ed68be76044816e9c3263af5e45d19c22536`。新規展開したarm64実行ファイルは `10f9087369bc3be939c6f0b22e2d4faf19109494c74364698856b12188dcc4df`。標準160件と比較159件のCTestが通過した。再リンクの実行コードは展開候補と一致し、描画専用140オブジェクトのJUCEヘッダー参照は0件。製品の静的リンクは `juce_graphics` 18入力・`juce_gui_basics` 5入力。[候補と監査](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-signed.uZ2l54/)

英語2×の共有・独立方式と日本語1×の独立方式で、子文書2つの切替・移動・リサイズ・最小化・復元・閉鎖と診断を再試験した。ピッチの矢印は57→58→57、Muteの縦スクロールは0→1→0だった。[独立](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/candidate-independent-en2/) · [共有](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/candidate-shared-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/candidate-independent-ja1/) · [スクロールバー](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/candidate-scrollbars-en2/)

ルーラーの時計・小節の切替とトラック選択、WaveのVariation 1の変更・Undo、Zoomと展開・折りたたみを照合した。Compose Chordsは現行のAppKitシートの入口から開き、SeedとComposeへのTab、Esc後のProject全ファイルの一致を確認した。[ルーラー](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/controls/meter-candidate-ruler/) · [Wave](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/controls/wave-music-candidate-variation/) · [Compose Chords](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/controls/native-compose-candidate/)

EV2785の2×で `Vertical Integration.pro` を独立方式で開いた。ビルド停止中に先行 `ef9056c3…` と候補を各方向2回ずつ計8回測った。候補4試行のスクロール24回とズーム14回はすべて画面に反映した。比較した先行の横第1試行はズーム14回のうち13回を可視変化として検出した。48 kHzの再生は経路・外部コールバック・締切の欠落が全8試行で各0件だった。[画面反映と音声](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/timing/comparison.json)

| 入力から画面反映までのp95 | 先行の2試行（ms） | 更新要求を変更した候補の2試行（ms） |
| --- | --- | --- |
| 横スクロール | 60.078・64.518 | 48.616・47.452 |
| 横ズーム | 124.651・61.242 | 50.081・65.678 |
| 縦スクロール | 42.871・43.576 | 50.205・42.054 |
| 縦ズーム | 54.284・40.629 | 43.288・51.210 |

横スクロール時の1261×687 ptの更新後に発生した1256×474 ptの描画は、先行の各試行でスクロール24回・ズーム14回、候補では各0回だった。横スクロールの描画完了から画面反映までのp95は43.752〜43.831 msから28.829〜31.756 msに短縮した。残るズームと縦スクロールの試行差は統合候補で比較する。[描画要求と画面反映の区間](../../local/juce-retirement-dec01/appkit-timeline-state-redraw-proof.nyNv4C/timing/display-stages-summary.json)

候補、操作ログ、画像、計時と音声モニター資料をCT2000X8へ保管した。[保管台帳](../../local/external-storage/juce-retirement-timeline-state-redraw-2026-12-05.tsv)
