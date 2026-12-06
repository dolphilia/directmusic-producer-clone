# macOS C++版のJUCE描画を退役するための完了計画

2026-12-06策定。対象は `apps/desktop` のmacOS C++版。既定のmacOS Releaseから、アプリ所有UIの描画・組版・部品・画面提示を担うJUCE実装を除去する。既に動いているReskia描画、AppKit窓、既存の編集コマンドと文書モデルを土台にする。入力・フォーカス・アクセシビリティはJUCE GUIを外す範囲で移行する。GUIを持たないJUCEの音声・MIDI・プラグインホストは使用できる。C移植、保持型UI、音楽エンジンの刷新は後続計画で扱う。[旧計画と受入履歴](macos-juce-rendering-retirement-plan.md) · [現行コードの調査](../development/macos-juce-retirement-source-survey-2026-12-06.md) · [退役後の導入計画](macos-post-juce-integration-plan.md)

## 旧計画から引き継ぐ作業

| 旧計画の残件 | 今回の扱い |
| --- | --- |
| 横・縦Timeline、共有／独立子文書、主窓と作業領域の残存peer（段階2〜4・6b） | **実装する。** AppKitの親ビュー、入力、座標変換、前面・クリップ管理を共通化し、編集本体のpeerを撤去する。横Timelineのキーボード、バーの親、TreeからのWave受渡しを最初に扱う。 |
| 浮動Properties、各Designer、専用ダイアログと共用部品（段階2〜4・6b） | **製品に残るホストと部品を移す。** 直接AppKit化済みのページと窓は再利用する。掲載済みのフォームを順に再移植する工程は閉じ、標準構成で到達する部品や入力経路を共用クラスごとに片付ける。 |
| メニュー、浮動ツールバー11本、Project Tree、Help、プラグイン画面（段階4〜5） | **受入履歴を引き継ぐ。** これらの画面を再移植する必要はない。ホスト撤去の影響を受けるメニューのアンカーやフォーカス、ドラッグ、補助窓、プラグインを開く窓だけを該当変更で確認する。 |
| GUIリンク監査、比較構成の撤去、配布候補（6a・6c） | **完了条件にする。** 既定プリセットをAppKit／Reskiaへ切り替え、macOS製品から旧描画構成を削除する。クリーンビルドと署名済み展開候補で、GUIモジュールがリンクされないことと代表操作を確認する。 |
| 横・縦の可視更新、日英・窓幅・倍率、PNG、Help印刷と異常時の復旧（段階3・6c） | **変更範囲の代表確認と最終確認に絞る。** 全フォームの組合せ、毎回の画素比較、p95の反復計測、全サーフェスの強制失敗試験は引き継がない。描画・入力の欠落、再現する遅延、合成や復旧を変えた箇所を対象にする。 |
| 異なる倍率の物理画面間の移動、音響録音・聴取、物理Option＋Space（6c） | **機器による確認を記録する。** 新しい提示・入力経路は倍率変更と該当ショートカットの動作を確認する。物理2画面の移動、実音の収録と聴取、物理キーでの未確認事項は機器を使える時点で追試し、描画退役の完了条件から外す。再生の確認には同じ候補の48 kHzコールバックを使う。[旧計画の機器条件](../development/macos-juce-retirement-integration-hardware-2026-12-04.md) |

## 実施順

### 1. 横TimelineでAppKitの編集ホストを完成させる

- 直近の受入済み候補 `211254c07cd36a1ceec5e77d3c4c02aa3b3d71c2f3358983176abebc0ab09837` を比較に使う。作業ツリーのAppKitキーボード差分では、フォーカス到達後に右矢印が編集へ届いていない。まず右矢印とショートカットの配送を直し、編集コマンドの二重実行と、テキスト入力・シートからのキー横取りがないことを確認する。[候補と再開地点](../development/macos-juce-retirement-native-timeline-controls-2026-12-06.md#作業の再開地点) · [直近の未受入試験](../../local/juce-retirement-dec01/appkit-native-timeline-keys-proof.Vau3Zu/timeline-keys-fixed-en2.driver.log)
- スクロールバーとメニューの親をAppKitの編集ビューから受け取る。TreeからのWaveドラッグは、最前面の文書と表示領域をAppKit側で特定し、文書ローカル座標で既存の配置処理を呼ぶ。独立の横Timelineで編集入力用peerを外し、共用のAppKitホストを共有の横Timelineにも使う。[バーの接続](../../apps/desktop/src/editors/Timeline.cpp#L3930) · [ドロップ先の探索](../../apps/desktop/src/appearance/Workspace.cpp#L713)
- 区切りは、共有／独立のどちらでもTimeline本体にpeerがなく、編集面で選択・ドラッグ・Esc、矢印・Undo、スクロール・ズーム、TreeからのWave配置と保存・再読込ができること。二つの子文書を重ね、入力とドロップが前面の文書に届くことも一度確認する。

### 2. 縦Timelineと残る文書を同じホストに載せる

- 縦TimelineのReskia面に、同じAppKitホストから可視領域・イベント・フォーカスを渡す。`VerticalCanvas::syncNativeTimeline` のpeer前提を外す。位置線、縦方向の座標、スクロール・ズーム、音符かWaveの代表編集を共有／独立で確認する。[縦Timelineの接続](../../apps/desktop/src/editors/VerticalSegment.inc#L724)
- `DirectEditorPresentation` の入口で、独立時だけ直接載る文書と、共有や埋め込みで旧入力を使う文書を洗い出す。DLS、AudioPath、ToolGraph、Scriptのpeer参照と、Wave項目やObjectGraphの埋め込み条件を優先する。固有の編集ロジックとReskiaの描画データは再利用し、親・座標・フォーカスの切替を共通側で解消する。[文書の載せ替え](../../apps/desktop/src/appearance/Workspace.cpp) · [描画ビューの接続](../../apps/desktop/src/sequence/SequenceView_mac.mm)
- 区切りは、共有・独立および埋め込みの到達経路がAppKit側に揃い、重なり・シート・最小化／復元を含めて、表示と入力が意図した文書に届くこと。

### 3. 共用部品を移し、JUCE GUIを引く型を外す

- `Component` と `LookAndFeel` に残る部品状態、`getPeer()` から取るメニュー・入力欄・カーソルのアンカー、`KeyPress`／`MouseEvent`／ドラッグの受渡しを、既存のAppKitビューと製品側のイベント・状態へ移す。Table・Viewport・Property Page・ボタンの順は、同じ依存を使う画面をまとめて選ぶ。汎用型を新設する前に既存の `AppKitEditorPointer`、`NativeAppKitWindow::KeyStroke`、`NativeApplicationCommands`、`sequence::Rect` や編集イベントを再利用する。[残存箇所と置換先](../development/macos-juce-retirement-source-survey-2026-12-06.md#コードの残件)
- `ProducerLook` やTimelineの比較専用描画、標準にも残る空の `paint(juce::Graphics&)`、呼び出し元のないJUCE描画ヘルパーを削除する。共有関数は呼び出し元を追い、現役の文字幅・座標計算だけを既存のReskia／Core Textと製品側の幾何型に移す。診断PNG、Help印刷、失敗時の表示も、必要な出力をAppKit／Reskiaで完結させる。
- 区切りは、標準アプリのソースとターゲットからJUCE GUI／Graphicsヘッダーを外せること。比較構成の削除を妨げる旧コードは、この段階から消してよい。既存の署名済み候補で比較を続けられる。

### 4. 既定Releaseを切り替え、旧描画を削除する

- 策定時点では `PRODUCER_DESKTOP_RESKIA` が既定OFFだった。Reskiaの固定版を解決できる構成を実装し、通常のmacOS Debug／ReleaseをAppKit／Reskiaへ切り替える。旧macOS製品の `juce_add_gui_app`、比較専用の入力・描画・実行時切替と `juce_gui_basics` のリンクを削除する。[アプリのターゲット](../../apps/desktop/CMakeLists.txt) · [既定プリセット](../../CMakePresets.json)
- `juce_audio_processors_headless` とAppKitへのAU／VST3ビュー接続を使い続ける。製品側の汎用パラメーター表示は既存のAppKit／Reskiaを使う。外部プラグインが所有するビューとの境界では、ホスト側の表示・閉鎖・フォーカスを確認する。[プラグインの受入記録](../development/macos-juce-retirement-plugin-probe-2026-11-30.md)

## 検証と完了判定

変更ごとに標準をビルドし、関連CTestと、変更が通る通常の入口を一つ以上確認する。編集経路を変えた場合は保存・別起動まで、ホストを変えた場合は子文書の切替・Esc・フォーカスまで試す。日英や1×／2×は、文字・入力・倍率に影響する差分に使う。記録は候補の識別子、素材と操作、結果、未確認事項を一つの実行記録にまとめる。

完了には、以下を同じ既定macOS arm64 Releaseから作った署名済み展開候補に結び付ける。

1. **構成とバイナリ。** 外部作業ディスクでクリーン構成・ビルドし、全CTestを通す。製品ターゲットのコンパイル依存、リンク入力とリンクマップ、未stripシンボル、配布バンドル内の各Mach-Oの動的依存を照合する。`juce_graphics`、`juce_gui_*` の入力・シンボル・同梱物が0で、アプリ所有UIにJUCE由来の別名描画・旧フォールバックがない。既存の監査には残存件数を期待するassertがあるため、最終確認ではゼロを要求する。[監査の起点](../development/macos-juce-retirement-source-survey-2026-12-06.md)
2. **表示と操作。** 既存Projectを開き、共有／独立の横・縦Timelineと、浮動Propertiesの代表フォームで編集・Undo・保存・別起動を確認する。TreeからのWave配置、メニュー・モーダルからのフォーカス復帰、日本語入力、ウィンドウの重なり、倍率変更後の再描画とヒット位置、移行した共用部品のアクセシビリティを代表例で確認する。診断PNGとHelp印刷は各1件、汎用と専用のAU／VST3エディターは既存フィクスチャで開閉を確認する。
3. **再生中の表示。** 同じ候補と既存素材で、横・縦それぞれのスクロールとズームが取りこぼされず、位置線が更新され、48 kHzで再生・停止できることを確認する。欠落や操作を妨げる遅延が出た場合だけ旧候補と計測を揃える。音声処理を変更した場合は既存の範囲WAVも比較する。

## 2026-12-06の完了判定

共有／独立の横・縦Timelineを同じAppKit文書ホストに載せ、両方式で編集本体にpeerがないことを確認した。横Timelineのキーボード配送、モーダルでの日本語テキスト編集、重なりを変えたWaveドロップ、別起動を照合した。文書ホストを使う入口を直接提示型に揃え、Wave項目と埋め込みContainerも確認した。

Project Tree、デザイナー、共用メニュー、浮動Propertiesの状態と入力をAppKit側へ移した。作業領域は文書の直接提示インターフェースを保持し、座標・クリップと参照Segmentの提示もAppKitで扱う。各Designer、内蔵Variation Choices、共用テーブル・フォームとChordMap鍵盤の移行を確認した。横・縦Timelineの編集面、トラック部品、スクロールバー、座標とカーソルを製品側の状態とAppKitビューへ移した。[ホスト移行の実行記録](../development/macos-juce-retirement-timeline-host-2026-12-06.md)

旧描画と比較構成を削除し、通常のmacOSプリセットを固定ReskiaのAppKit構成に切り替えた。DebugとReleaseの全CTest各160件が通過した。署名済み展開Release `7c2586f8cb58f0c31bf131dab0078eff665dd4045e9d3125f201969a58498610` でGUI系のコンパイル依存、リンク、シンボル、同梱依存がすべて0件だった。同じ候補で共有・独立の横・縦Timeline、Waveドロップ、浮動Properties、日本語IME、倍率変更、アクセシビリティ、診断PNG、Help印刷、AU／VST3の汎用・専用画面、48 kHz再生中のスクロール・ズームと位置線を確認した。完了条件を満たした。機器を使う追試は後続作業に引き継ぐ。[既定Releaseの検証記録](../development/macos-juce-retirement-release-2026-12-06.md) · [退役後の導入計画](macos-post-juce-integration-plan.md)
