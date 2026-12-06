# 作業領域の子窓からDocumentWindowを撤去

標準Releaseの子窓フレームを製品側で管理する。共有peerと独立AppKitビューで同じキャプション、内容の余白、最小化・最大化、閉鎖を使う。従来の編集コンポーネントと独立ビューの埋め込みpeer、リサイズ入力の `ResizableBorderComponent` は次段階へ引き継ぐ。リサイズ枠の描画と操作を分け、枠の塗りと影は既存のReskia面で扱う。[子窓の実装](../../apps/desktop/src/appearance/Workspace.cpp) · [先行のAppKit面](macos-juce-retirement-workspace-appkit-surface-2026-12-04.md)

arm64展開候補の実行ファイルは `f70680923c2f78d24d0ef80f183141a7bc8d98c54f611bb8ccd9775386d76580`、ZIPは `74f246d21e87f3968fc8f03b0f3f8d330cc7665799672948ad145d27ef0c4ac0`。標準ReleaseのCTest 160件、比較構成159件が通過した。標準の `Workspace.cpp.o` から `DocumentWindow`、`ResizableWindow` と `MultiDocumentPanel` の参照を外した。比較構成の子窓はこれらの型を使う。描画専用ターゲット50オブジェクトにJUCEヘッダー参照は0件。再リンクの実行コードは展開候補と一致し、標準の静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補](../../local/juce-retirement-dec01/appkit-workspace-child-frame-signed.DmJTL1/) · [製品オブジェクトの依存](../../local/juce-retirement-dec01/appkit-workspace-child-frame-signed.DmJTL1/linkage/workspace-imports.json) · [リンク監査](../../local/juce-retirement-dec01/appkit-workspace-child-frame-signed.DmJTL1/linkage/linkage/summary.json)

`Windows Focus Baseline.pro` のDenseStripsとVelocityを同時に開き、英語2×の通常方式と独立AppKitビューで移動、枠のドラッグによるリサイズ、前面切替、押下、最小化と復元、最大化と復元、ボタンとCommand+Wでの閉鎖、Close Allを照合した。13状態ずつの子窓ボタンとTimelineスクロールバーのAX位置・寸法・有効状態は先行 `d852687f…` に一致した。各3,064,416画素の作業領域では最大差が通常2,010画素、独立1,970画素で、最大4階調だった。日本語900 pt・1×の診断PNGで倍率往復、英語で初回の枠描画失敗からの復旧を確認した。独立方式の48 kHz再生ではズームとStopを実行し、52,083非ゼロフレームと停止後のピーク0を記録した。期限超過・外部callback欠落・ルーティング欠落は0件だった。[AX位置と有効状態](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/ax-geometry.txt) · [画素計測](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/region-pixels.txt) · [独立ビューと再生](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/candidate-separate-en2/) · [診断と倍率往復](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/candidate-separate-ja1/) · [初回復旧](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/candidate-initial-en2/)

`Timed Event Proof.pro` では子文書から浮動PropertiesのScript時刻欄を開き、負のTick、Tab・Shift+Tab、スピンとUndo／Redoを照合した。Script・Segment Triggerの独立フォームでEscと確定も試し、保存SGPは各ケースで先行と全バイト一致した。[浮動Propertiesと独立フォームの回帰](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/timed-properties/)

独立ビューの `Vertical Integration.pro` を使い、英語2×の横・縦Timelineを先行と候補で各4試行測った。各試行でスクロール24回とズーム14回が反映され、48 kHzの期限超過・外部callback欠落・ルーティング欠落は0件だった。縦スクロールのA試行では、入力送信からAppKit受信までのp95が11.6→21.3 ms、提示から画面反映までが32.7→40.6 msだった。横・縦の時間差は統合候補で再試験する。[操作と音声の集計](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/timing/comparison.json) · [描画と提示の区間別集計](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/timing/display-stages.json) · [入力受信の区間別集計](../../local/juce-retirement-dec01/appkit-workspace-child-frame-proof.X0jvwP/timing/event-receive.json)

| 向きと操作 | 先行p95（ms） | 候補p95（ms） |
| --- | ---: | ---: |
| 横スクロール | 73.7–81.3 | 78.6–90.7 |
| 横ズーム | 92.5–113.4 | 103.1–120.9 |
| 縦スクロール | 51.3–61.9 | 69.2–72.1 |
| 縦ズーム | 117.1–129.5 | 101.8–129.4 |

候補264ファイルと検証資料1,452ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-workspace-child-frame-2026-12-04.tsv)
