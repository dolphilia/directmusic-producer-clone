# Project Treeの行をAppKitへ直接配置

標準のProject Treeから行のReskia面を保持していたJUCE子コンポーネントを外した。浮動とドックで枠と行の配置に同じ更新経路を使い、行のAppKit面を既存の入力peerの下へ置く。Treeの選択、開閉、スクロールとファイルの状態は既存ホストが管理する。行と枝線、挿入マーカー、ドラッグ像の描画処理を引き継いだ。[実装](../../apps/desktop/src/Main.cpp)

署名済みarm64展開候補 `01b3aaea369212f8b58d4086f3a251ccb78d5cfe0cb0d95465b34fe5af10f751`。ZIPは `b6b245a61be8fb046dffadb35164868d8fbc108a518fef4d0b20bf0578d4b0c8`。標準160件と比較159件のCTestが通過した。標準オブジェクトに旧行コンポーネント `RowsFace` のシンボルは0件だった。`juce_graphics` 18と `juce_gui_basics` 5入力、描画専用59オブジェクトのJUCEヘッダー参照0件を再照合した。[署名候補とCTest](../../local/juce-retirement-dec01/appkit-project-tree-rows-placement-signed.e4YWbE/) · [リンクとシンボル](../../local/juce-retirement-dec01/appkit-project-tree-rows-placement-signed.e4YWbE/linkage/)

英語2×で行の選択、枝の展開、F2とEsc、ドラッグの取消しを確認した。通常・選択・展開・ドラッグ取消し後のAXは先行と一致した。浮動時の開閉と矢印、ドロップとEsc後のドラッグ像の消去を追加で確認した。日本語1×では行の初回描画失敗から復旧し、同じ操作を続けられた。`S3 Study.pro` の長い一覧を横・縦にスクロールし、同じ行の位置を `(49,583)`→`(-344,583)`→`(-344,373)`→`(49,583)` ptへ戻した。[日英、浮動とスクロール](../../local/juce-retirement-dec01/appkit-project-tree-rows-placement-proof.PAslmf/)

## 横・縦Timelineの再計時

同じ表示と操作列で先行 `a676f664…` と今回の候補を2試行ずつ、横・縦の順に計測した。全8試行でスクロール24回とズーム14回が画面に反映された。素材ハッシュはすべて操作前後で一致し、48 kHzで有限ループ後に自然停止した。経路、外部callbackの欠落と期限超過は全試行で0件だった。[計時と各試行のログ](../../local/juce-retirement-dec01/appkit-project-tree-rows-placement-proof.PAslmf/timing/) · [外付け保管台帳](../../local/external-storage/juce-retirement-project-tree-rows-placement-2026-12-04.tsv)

| 入力から画面反映までのp95 | 先行の2試行の範囲（ms） | 今回の2試行の範囲（ms） |
| --- | ---: | ---: |
| 横スクロール | 80.197〜82.358 | 71.077〜73.163 |
| 横ズーム | 87.759〜126.941 | 85.364〜103.259 |
| 縦スクロール | 48.397〜57.187 | 44.115〜60.585 |
| 縦ズーム | 85.390〜92.060 | 68.800〜83.462 |

今回のズームの描画開始から提示までは各試行のp95が6.063〜7.014 ms、AppKit受信から全域の更新要求までは0.132〜0.244 msだった。横ズームの提示から画面反映までは48.887〜87.318 msで試行間の幅が残り、統合候補で再計時する。[入力から画面反映](../../local/juce-retirement-dec01/appkit-project-tree-rows-placement-proof.PAslmf/timing/comparison.json) · [表示処理の区間](../../local/juce-retirement-dec01/appkit-project-tree-rows-placement-proof.PAslmf/timing/display-stages.json) · [AppKit受信](../../local/juce-retirement-dec01/appkit-project-tree-rows-placement-proof.PAslmf/timing/event-receive.json)
