# Workspace背景と子文書の背面の直接配置

作業領域の背景と、共有peerの子文書の背面は、それぞれ `sequence::View` をAppKitへ直接配置する。背景と背面を保持していた2つのJUCE子コンポーネントを外した。Workspaceから論理矩形、可視範囲、既存のAppKitハンドルを渡し、露出・影・子文書順の計算を続ける。子文書の操作と本文は既存のWorkspaceとpeerが扱う。[配置と更新](../../apps/desktop/src/appearance/Workspace.cpp) · [AppKitへの提示](../../apps/desktop/src/sequence/SequenceView_mac.mm)

署名済みarm64展開候補のSHA-256は `b685dfe0e05047a4c88deea9d049f272693f7c7c03171f64cf0cf356e10dd5e3`、ZIPは `19b0fd352d431a4ff3666dc33a4a6029a25f5553adc2351ed4cf32dc55d0b70b`。標準Release160件と比較159件のCTestが通過した。再リンクの実行コードは展開候補と一致した。静的リンクは `juce_graphics` 18と `juce_gui_basics` 5入力で、描画専用ターゲット59オブジェクトのJUCEヘッダー参照は0件だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-workspace-background-placement-signed.rGCZm4/) · [リンク監査](../../local/juce-retirement-dec01/appkit-workspace-background-placement-signed.rGCZm4/linkage/linkage/summary.json)

`Windows Focus Baseline.pro` のDenseStripsとVelocityで、英語2×の共有・独立表示を先行候補 `a676f664…` と比較した。移動、前面切替、最小化・復元、最大化・復元、全閉鎖の各操作が通り、Project一式のバイトを保持した。1状態あたりの3,064,416画素の作業領域で、差の最大は共有2,017画素、独立1,750画素だった。色チャンネルの最大差は共有4、独立5。開始時の診断PNGでは同じ作業領域の全画素が一致した。[共有表示](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/candidate-shared-en2/) · [独立表示](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/candidate-independent-en2/) · [画素計測](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/region-pixels.txt) · [診断PNGの照合](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/diagnostic-pixels.txt)

英語2×で背景の初回描画失敗から復旧した。日本語1×の診断と、文書を開いた状態の1×→2×→1×で倍率変更失敗時に直前のフレームを保持し、操作を再開した。独立表示の横Timelineで48 kHzの再生中にズーム・停止し、42,442非無音フレームを処理した。停止ブロックのピーク、外部callback欠落、期限超過とルーティング欠落は各0だった。[初回復旧](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/candidate-initial-en2/) · [日本語の描画復旧](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/candidate-ja1/) · [再生中のズームと停止](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/candidate-playback/)

横・縦Timelineの再計時では、EV2785の2×で `Vertical Integration.pro` を使い、先行と今回を各方向2試行ずつ測った。全8試行でスクロール24回とズーム14回の画面反映を採取した。48 kHzの再生は24,576 tickで自然終了し、音声欠落・期限超過は0件だった。入力ファイルは各試行で一致した。終了時のフォーカスを失った試行では検証用プロセスを終了する手順に戻し、横の先行2回目を再試行した。縦の先行1回目は終了操作前に得た全計測を採用した。[全試行と音声](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/timing/comparison.json)

| 入力から画面反映までのp95 | 先行（ms） | 今回（ms） |
| --- | ---: | ---: |
| 横スクロール | 72.650–80.224 | 77.873–81.597 |
| 横ズーム | 89.870–101.353 | 102.878–114.768 |
| 縦スクロール | 59.032–76.728 | 50.777–58.368 |
| 縦ズーム | 85.667–90.965 | 93.891–103.178 |

横ズームでAppKit受信から全体更新要求までのp95は0.172〜0.188 msだった。横で最も遅い試行では入力送信からAppKit受信までのp95が38.797 ms、提示から画面反映までは60.989 msだった。描画開始から提示までは全試行で6.175〜7.514 msだった。横・縦のズームに残る画面反映の差を統合候補で再試験する。[AppKit受信と更新要求](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/timing/event-receive.json) · [描画・提示と画面反映](../../local/juce-retirement-dec01/appkit-workspace-background-placement-proof.jINBqF/timing/display-stages.json)

候補264件と検証資料1,446件をCT2000X8に保管し、署名とハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-workspace-background-placement-2026-12-04.tsv)
