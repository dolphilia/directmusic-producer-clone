# 浮動子文書のタイトルボタン

浮動子文書の閉じる・最大化・最小化をAppKitの入力とアクセシビリティへ移し、Reskiaでタイトル枠と一緒に描く。重なった子文書では、見えている範囲で入力を受ける。最前面の文書だけがボタンを実行できる。Timeline下端とWorkspaceツールバーで使用しているAppKit入力をタイトルボタンでも共有する。[文書の枠とボタン](../../apps/desktop/src/appearance/Workspace.cpp) · [ボタンのAppKit入力](../../apps/desktop/src/appearance/AppKitControlButtons_mac.mm)

署名済み展開候補のarm64実行ファイルは `086aac7c9c5262a841410aa1decddbc05290dd9cdb1136da9d192829685c76dd`、ZIPは `50826c2988687d3ae3069cdb840da7b71fff3631d46353f88765a313e6238f5b`。標準Releaseは160件、比較構成は159件のCTestが通過した。標準の `Workspace.cpp` に旧ボタン生成の直接参照は0件。AppKit入力オブジェクトのJUCEヘッダーとインポートはともに0件だった。製品は `juce_graphics` 18、`juce_gui_basics` 5オブジェクトを静的にリンクする。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-child-controls-signed.Si9WSb/)

`Windows Focus Baseline.pro` の `DenseStrips` と `Velocity` を英語1280 pt・2×の共有・独立ビューで開いた。タイトルの移動と枠のリサイズ、ダブルクリック最大化と元の位置・寸法への復元、ホバー・押下、最小化・復元、閉じるボタン、Cmd+W、Close Allを照合した。3ボタンのAX矩形は先行 `01d7f72a…` と一致し、通常・ホバー・押下・復元後の58×16 ptの8領域を比較した結果、計29,696画素が全て一致した。[共有](../../local/juce-retirement-dec01/appkit-child-controls-proof.imgC4h/shared-en2/) · [独立](../../local/juce-retirement-dec01/appkit-child-controls-proof.imgC4h/separate-en2/) · [ボタン領域の画素比較](../../local/juce-retirement-dec01/appkit-child-controls-proof.imgC4h/window-control-crops.txt)

日本語900 pt・1×の独立ビューで900×582 pxの診断PNGを採取した。倍率変更時に直前の枠を保持し、1×→2×→1×でボタン操作が復旧した。48 kHzのCore Audioで `Velocity` の再生中にズームし、停止後のモニターで累積非無音29,685フレーム、ピーク0、ルーティング・コールバック・期限超過の欠落各0件を確認した。日本語の初回試行は英語のスクロールバー名を検索する検証手順で止まった。枠ドラッグを再試験する英語2×とは別に、日本語で診断・復旧と操作を再実行した。[日本語の診断・復旧と再生](../../local/juce-retirement-dec01/appkit-child-controls-proof.imgC4h/separate-ja1-retry/)

## 共用したズーム入力の計時

`Vertical Integration.pro` を使い、独立ビューの横・縦を先行・候補とも2回ずつ、順序を入れ替えて計測した。Workspaceの同じZoom In／Outを使用した。全8試行でスクロール24回とズーム14回が画面に反映され、保存素材のハッシュは前後で全件一致した。各試行は48 kHzで自然終了し、非無音1,117,907フレーム、配送・コールバック・期限超過の欠落は各0件だった。[操作列・描画と音声のログ](../../local/juce-retirement-dec01/appkit-child-controls-proof.imgC4h/timing/)

| 入力から画面反映までのp95 | 先行 | 候補 |
| --- | ---: | ---: |
| 横のスクロール | 72.5–82.0 ms | 79.0–89.4 ms |
| 横のズーム | 89.6–103.6 ms | 98.5–111.2 ms |
| 縦のスクロール | 65.1–71.9 ms | 50.4–57.3 ms |
| 縦のズーム | 101.1–116.3 ms | 72.8–107.6 ms |

横のズーム描画p95は先行4.9–5.1 ms、候補5.1–5.2 ms。提示p95は各0.82–0.86 ms、0.84–0.90 msだった。横の画面反映の時間差は統合計測に引き継ぐ。[入力・描画・提示の集計](../../local/juce-retirement-dec01/appkit-child-controls-proof.imgC4h/timing/comparison.json)

候補264件と検証資料1,214件をCT2000X8へ保管し、全件のハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-child-controls-2026-12-04.tsv)
