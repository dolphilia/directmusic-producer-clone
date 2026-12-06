# macOS C++版に残るJUCE描画とGUI依存の調査

2026-12-06。調査対象は現在のローカル作業ツリーの `apps/desktop` と、RTL9210B-CGの既存Release構成。未コミットのキーボード差分を含むソース、同構成の現行オブジェクト、直近の受入済み候補の監査記録を照合した。[完了計画](../plans/macos-juce-rendering-retirement-completion-plan.md) · [旧計画の残件](../plans/macos-juce-rendering-retirement-plan.md#現在の残件)

## 調査結果

| 見たもの | 確認できたこと |
| --- | --- |
| 受入済みarm64候補 `211254c0…` のリンク入力・描画ターゲット | `juce_graphics` 18入力、`juce_gui_basics` 5入力、`juce_audio_processors_headless` 3入力。`juce_gui_extra` とGUI付き `juce_audio_processors` は0。描画専用143単位のJUCEヘッダー参照は0。受入時の製品側74単位で、監査対象のJUCE描画・文字・画像メソッドへの直接参照は0だった。[リンク入力・コンパイル依存・シンボル](../../local/juce-retirement-dec01/appkit-native-timeline-lane-headers-signed.MCvEuQ/linkage/linkage/summary.json) · [受入記録](macos-juce-retirement-native-timeline-controls-2026-12-06.md#mutewaveparameter内蔵patternとsequence-ccの見出し) |
| 現行ソースをReskia有効の実際のフラグで前処理 | `build/juce-retirement-dec01-release/compile_commands.json` から `producer_desktop` の製品ソース74単位を選び、`-c` を `-E` に変更して全件を前処理した。製品ソースに絞り、パスを正規化して重複を除くと、`juce::Graphics`、`Image`、`Path`、`Font` などの候補が116箇所、`getPeer`、`addToDesktop` などが40箇所だった。前者のうち横Timelineが63箇所。型宣言、空のオーバーライド、呼び出しのないヘルパーを含む。実行経路は下表のとおり追跡した。 |
| 現行の製品オブジェクト | 受入済み候補のリンクマップにあるアプリ本体の74ファイル名を選び、標準ビルド側で `nm -uC` の未定義参照を調べた。`juce::Component::` が34単位、`KeyPress::` が21、`Button::` が19、`MouseEvent::` が14、`Desktop::` が8。アプリ側からの `Graphics::`、`Font::`、`Image::`、`Path::` の直接参照は見つからなかった。 `Main.cpp` には `TextEditor::getText()` と型情報への参照が残る。比較ビルドで生成された古いオブジェクトを誤って集計しないよう、ディレクトリ内の全ファイルは対象から外した。 |
| 既定構成と比較構成 | 監査に使ったReleaseは `PRODUCER_DESKTOP_RESKIA=ON` を設定した既存のビルド。リポジトリの `macos-release`／`macos-debug` はこのフラグを設定せず、`apps/desktop/CMakeLists.txt` の既定OFFを使う。既定では `juce_add_gui_app` とGUI付きプラグインホストが選ばれる。明示ONでも `juce_gui_basics` は共通のリンク指定で入る。両方とも新計画で解消する。[プリセット](../../CMakePresets.json) · [デスクトップのターゲット](../../apps/desktop/CMakeLists.txt) |

前処理、オブジェクトの参照、リンク入力は別の確認である。前処理に残る描画関数がそのまま配布物の実行経路になるわけではなく、直接描画参照が0でも、JUCEの部品とpeerがバイナリの描画実装を引き込む。今回の調査で新しい候補のリンクやGUI実行は行っていない。

## コードの残件

| 経路 | 確認した依存と移行先 |
| --- | --- |
| 横Timelineの編集本体・ドロップ | `AppKitEditorPointer` でスコア面にフォーカスが届くが、最新の未受入試行では右矢印で `editCursor` が進まなかった。 `Canvas::syncNativeDocumentScrollbars` は `editor.getPeer()` から親を取得する。TreeのWaveドロップ先探索は直接表示のエディターを除外し、`ReskiaDragImage` はJUCEコンポーネントの `getLocalPoint` で座標を変換する。AppKitの編集ビュー、前面文書の判定、文書ローカル座標、既存の編集コマンドへ置き換える。[キー配送](../../apps/desktop/src/appearance/AppKitEditorPointer_mac.mm) · [バーの親](../../apps/desktop/src/editors/Timeline.cpp#L4895) · [ドロップ先](../../apps/desktop/src/appearance/Workspace.cpp#L353) · [座標変換](../../apps/desktop/src/appearance/ReskiaDragImage.cpp#L69) · [未受入試験](../../local/juce-retirement-dec01/appkit-native-timeline-keys-proof.Vau3Zu/timeline-keys-fixed-en2.driver.log) |
| 縦Timelineと文書ホスト | `VerticalCanvas::syncNativeTimeline` に `getPeer()` と `isShowing()` を要求する表示経路が残る。共有方式で使う `Main::editorInputHost_` と独立方式の `Workspace::Window::attach` はJUCE入力を仲介し、直接表示しない文書では `addToDesktop` が動く。独立方式のReskia表示面とAppKit枠は再利用し、共有・独立・埋め込みの編集入力を文書ホストに揃える。[縦Timeline](../../apps/desktop/src/editors/VerticalSegment.inc#L760) · [主窓の接続](../../apps/desktop/src/Main.cpp#L5555) · [文書の埋め込み](../../apps/desktop/src/appearance/Workspace.cpp#L267) |
| 文書、Propertiesと共用部品 | `NativeEditorCanvas` は直接親への接続とpeerから親を探す経路を併せ持つ。DLS、AudioPath、ToolGraph、Script、および汎用Propertiesのメニュー、一覧、ドラッグやフォーカスにpeer参照が残る。Wave項目とObjectGraphには直接提示を制限する条件がある。 `NativeFixedTable`、`NativeOutlineViewport`、`NativePropertyPageDeck`、`ScrollControl`、`ProducerLook` では描画がReskiaでも部品の枠組みやイベントがJUCEに残る。既存のAppKit部品を使い、値・選択・履歴は製品側で保持する。[共用描画ビュー](../../apps/desktop/src/appearance/NativeEditorCanvas.h) · [Properties](../../apps/desktop/src/editors/ProducerProperties.cpp) · [共用表](../../apps/desktop/src/appearance/NativeFixedTable.cpp) · [共用ビューポート](../../apps/desktop/src/appearance/NativeOutlineViewport.cpp) |
| 共用の窓、キー、メニュー、カーソル | `AppKitWindow` は `NSWindow` にJUCEのpeerを埋め込める。共用コンテキストメニューはコンポーネントからpeerを探して表示し、カーソルの実体が `NSCursor` でも所有領域の追跡にはJUCEを使う。Mainの編集・Helpコマンドは `TextEditor` 型を参照する。AppKitの親ビュー、first responder、テキスト選択とキー入力、カーソル領域へ直接接続する。[埋め込み窓](../../apps/desktop/src/appearance/AppKitWindow_mac.mm#L80) · [メニュー](../../apps/desktop/src/appearance/ClassicContextMenu.h) · [カーソル](../../apps/desktop/src/appearance/AppKitCursor_mac.mm) · [Helpの入力経路](../../apps/desktop/src/Main.cpp#L9597) |
| 明示的な旧描画、組版と出力 | 横Timelineの標準 `paint` は空だが、`paintTrackRules`、`paintRuler`、時刻トラック用の文字幅・描画ヘルパーが標準の前処理結果に残る。 `ProducerLook`、エディターと共用部品の `Graphics&` オーバーライドには、空実装やReskiaへの更新通知もある。JUCE描画の呼び出し先を持つ旧コードは、標準から到達する経路の有無を確認して削除する。現役の文字幅・座標にはReskia／Core Textと製品の型を使う。 `juce::Point`、`Rectangle`、`Colour` 自体の宣言も `juce_graphics` にある。主窓の `--snapshot` は標準でAppKit、Help印刷はmacOSの印刷経路を使用する。比較側に残るJUCEによるスナップショット、画像・SVG・カーソル生成を製品構成から外す。[Timelineの比較描画](../../apps/desktop/src/editors/Timeline.cpp#L10622) · [ProducerLook](../../apps/desktop/src/appearance/ProducerLook.cpp) · [診断PNG](../../apps/desktop/src/Main.cpp#L6058) · [Help印刷](../../apps/desktop/src/appearance/HelpPrint_mac.mm) |
| プラグインと他ターゲット | 標準側のAUとVST3には既にネイティブビューを開く経路がある。製品側のGUI付きホストを削除し、headlessと既存のAppKitを残す。C／Rust試作の `prototype-bridge` は別のターゲットでGUIモジュールを使用する。製品とのリンクが独立していることを確認する。[プラグインの受入](macos-juce-retirement-plugin-probe-2026-11-30.md) · [試作用ターゲット](../../apps/prototype-bridge/CMakeLists.txt) |

## 比較時に再利用する記録

- 直近の署名済み候補には、独立横Timelineの見出しまでの受入と、標準160件・比較159件のCTest、横縦のスクロール／ズームと48 kHz再生がある。試行差の調査には既存素材と記録を使う。[比較候補と試験](macos-juce-retirement-native-timeline-controls-2026-12-06.md)
- 既存の `verify-linkage.py` は `juce_graphics` と `juce_gui_basics` の残存を期待している。最終候補ではリンクマップとリンク行でGUIモジュールが0であることを要求し、同梱Mach-Oにも対象を広げる。 `otool -L` は動的依存を調べ、静的リンクはリンク入力・マップ・未stripのシンボルで判定する。[監査スクリプトと結果](../../local/juce-retirement-dec01/appkit-native-timeline-lane-headers-signed.MCvEuQ/linkage/)
- 倍率の異なる物理画面間の往復と音響収録・聴取は未確認。手順は既存記録から利用できる。倍率変更時の描画とヒット位置、48 kHzコールバックの再生・停止は完了計画の統合確認に含める。[機器条件と手順](macos-juce-retirement-integration-hardware-2026-12-04.md)
