# 主窓のTopLevelWindow依存を撤去

標準Releaseの主窓コンポーネントから `juce::TopLevelWindow` を外した。AppKitが主窓のタイトル、位置、最小化、全画面と前面復帰を扱う。Project Treeの初期フォーカスはAppKitのキーウィンドウ通知後に既存の選択状態を見て復元する。F1は従来のHelpコマンドへ渡す。主窓の本文と入力の埋め込みpeerは継続して使う。[主窓と入力の接続](../../apps/desktop/src/Main.cpp) · [AppKitのキーウィンドウ通知](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

arm64展開候補の実行ファイルは `72150bc4e8542309fc181280730660c02d9ea924e51ff90c9e71b89e56db1391`、ZIPは `6fe7715223c45e30cf9de0a86fb9c6d4d158c49d5be11a1b46b3d60b62c0ee74`。標準ReleaseのCTest 160件と比較構成159件が通過した。主窓クラス `Window` のRTTIの直接基底は標準で `juce::Component`、比較構成で `juce::DocumentWindow` だった。再リンクの実行コードは展開候補と一致し、描画専用ターゲット53オブジェクトのJUCEヘッダー参照は0件だった。静的リンクは `juce_graphics` 18入力、`juce_gui_basics` 5入力を保持する。[ビルド・CTest・署名候補](../../local/juce-retirement-dec01/appkit-main-component-signed.kYRYXF/) · [主窓の基底型](../../local/juce-retirement-dec01/appkit-main-component-signed.kYRYXF/linkage/main-window-base.json) · [リンク監査](../../local/juce-retirement-dec01/appkit-main-component-signed.kYRYXF/linkage/linkage/summary.json)

英語2×・日本語900 ptの1×で、タイトルからの移動、サイズ変更、全画面からの復帰、最小化と復元、通常サイズの保存と別起動を照合した。英語でOpenの取消し、閉じるボタン、未保存Projectの終了を取り消した際の主窓復帰と破棄を選んだ際の終了、F1のHelpとCmd＋Wでの復帰を確認した。コマンドラインとLaunchServicesからの起動・診断PNGを確認した。Project Treeで日本語IMEの候補、取消し、確定と再起動後の値を照合した。[英語の主窓](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/geometry-en2/) · [日本語の主窓](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/geometry-ja1/) · [未保存の終了確認](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/close-dirty/) · [F1 Help](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/help-f1/) · [起動と診断](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/launch/) · [日本語IME](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/ime/)

`Windows Focus Baseline.pro` の子文書2つを、共有peerと独立AppKitビューの両方式で開いた。ドラッグ、リサイズ、最小化、復元、Cmd＋W、Windowメニューの一括閉鎖を照合した。48 kHzで再生中のズームを行い、停止後ピーク0と外部callbackの欠落・期限超過0件を確認した。共有は2,637 callback・非ゼロ33,015フレーム、独立は2,749 callback・非ゼロ48,499フレームだった。[共有方式](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/workspace-shared-en2/) · [独立方式](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/workspace-independent-en2/)

英語2×の先行候補 `f44188c3…` と、初期位置、移動、サイズ変更、全画面、通常表示、最小化からの復元、Openの取消し、通常の別起動、全画面の別起動、全画面から戻した通常寸法の10矩形が一致した。背景の初回作成障害とリサイズ障害の後に、主窓の診断PNG、サイズ変更、Openの取消しと別起動を照合した。リサイズ障害のログには直前フレームの保持を記録した。[矩形比較](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/reference-geometry.txt) · [全画面での終了と別起動](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/geometry-candidate-fullscreen-en2/) · [初回復旧](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/main-backdrop-verified-initial-en2/) · [リサイズからの復旧](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/main-backdrop-verified-resize-en2/)

同一画面で2×→1×→2×と切り替え、倍率変更時のサーフェス作成障害で直前フレームを保持するログを確認した。窓矩形を保ち、復旧後に診断PNGを出力してF11で浮動Propertiesを開いた。[倍率往復と復旧](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/main-backing-scale-en2/)

ビルドを止めた状態で、`Vertical Integration.pro` の横・縦Timelineを先行と各2回ずつ比較した。8試行ともスクロール24回とズーム14回が可視反映し、48 kHzの外部callbackの欠落、ルーティング欠落と期限超過は0件だった。入力から可視更新までのp95は各試行の範囲を示す。横スクロールと横ズームの試行間の差を統合検証に引き継ぐ。[操作数・音声と可視更新](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/timing/comparison.json) · [描画と提示](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/timing/display-stages.json) · [入力受信](../../local/juce-retirement-dec01/appkit-main-component-proof.2SuJKx/timing/event-receive.json)

| 操作 | 先行候補のp95 | 主窓候補のp95 |
| --- | --- | --- |
| 横スクロール | 62.7–85.1 ms | 73.9–90.1 ms |
| 横ズーム | 96.9–105.6 ms | 96.5–110.1 ms |
| 縦スクロール | 59.3–65.2 ms | 55.5–67.9 ms |
| 縦ズーム | 104.7–132.6 ms | 101.7–103.2 ms |

候補265ファイルと検証資料1,702ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-main-window-host-2026-12-04.tsv)
