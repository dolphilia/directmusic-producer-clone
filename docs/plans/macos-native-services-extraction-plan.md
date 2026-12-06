# OS機能を独立Cライブラリへ切り出す計画

対象はProducer macOS C++版で使うファイルサービス、ネイティブ窓・入力とその周辺機能。共通の動作をC APIで公開し、AppKit・Win32などの実装を独立したCMakeプロジェクトのバックエンドに置く。Producerは統合作業用にコピーしたソースを静的リンクし、製品内の入口を一つずつ置き換える。統合完了後に各元リポジトリへ変更を反映する。本書は退役後の導入計画を補足する。 [退役後の導入計画](macos-post-juce-integration-plan.md) · [保持型UIの設計補足](macos-retained-ui-design-notes.md)

## 1. 切り出し工程の位置

**切り出しの準備はJUCE描画退役中に始め、製品への切替は退役完了後の段階1・2に置く。** 保持型UIは並行して試作し、行メニューを製品へ入れる時点で、必要な窓と入力の契約を接続する。追加のOSサービスは、その機能を使う画面の導入順に合わせる。 [JUCE描画退役の完了判定](macos-juce-rendering-retirement-completion-plan.md#検証と完了判定)

| 時期 | 独立ライブラリの作業 | Producer側の作業と区切り |
| --- | --- | --- |
| 退役中 | OS呼び出しを機能単位で棚卸しする。`windowhost` のC APIとAppKitバックエンドを二窓デモで照合し、macOSの試験版を別リポジトリの独立CMakeプロジェクトにする。第2バックエンドの準備と既存ライブラリの接続試験も進める。 | 接続点と比較手順を準備する。検証は `apps/window-host-prototype`、`apps/library-connection-tests`、`apps/retained-ui-prototype` または別リポジトリで行う。 |
| 退役完了直後・段階0〜1 | `libfileclipboard`、`libfiledialogbridge`、`libatomicwrite` の作業用コピーを独立接続試験で照合する。 | 署名済み展開候補を比較基準にして、Finder貼り付け、単純なOpenパネル、単一ファイル書き出しの順に切り替える。最初のファイルダイアログには既存のAppKit窓を親として渡せる。 |
| 段階2・ネイティブ窓 | 独立した `windowhost` のmacOSバックエンドと外部consumer試験で、浮動窓に必要な境界を固定する。第2バックエンドはWin32を第一候補にする。 | 浮動のSynth Status 1種類で、窓の作成・表示・親子関係・閉鎖・内容サイズ・フォーカスを移す。既存コンテンツと同じ操作で比較し、通過した範囲を浮動Propertiesと浮動Treeへ広げる。 |
| 段階3〜4・IMEと保持型UI | カスタム文字欄で `libimebridge` を接続するための編集・候補位置の契約を検証する。窓に付随する入力の取り出しを、行メニューと二窓で試す。 | ドックの行メニューは既存ホストでも導入を始められる。浮動側で `windowhost` との接続を照合する。規定の入力やAXが揃った画面から拡大する。 |
| 段階5以降 | カーソル、ファイルのドラッグ＆ドロップ、OSメニューなど、複数画面で共用できる機能を順次切り出す。 | 主窓・Timeline・プラグインを含む接点の変更は、それぞれの既存の受入ケースで比較する。 |

`libwindowhost` の作業用コピーは、単独ビルドと二窓のmacOS試験を通してから製品へ接続する。macOSでの製品試行とWin32の検証は並行できる。共通API／ABIの初回安定版は、第2バックエンドで同じ動作契約を実機確認してから判断する。第2バックエンドが揃うまでの対応状況はmacOS試験版と記録する。 [既存の窓試作と実績](../development/window-host-prototype-2026-12-04.md) · [独立接続試験の実績](../development/post-juce-preparation-2026-12-05.md)

## 2. 機能ごとの切り出し方

棚卸しの単位は `.mm` ファイル全体ではなく、「呼び出す機能・呼び出し元・渡すデータ・完了後の処理」とする。各行に、汎用C APIの候補、Producer固有の処理、対象OSでの提供可否、独立試験の入口を記録する。一つのネイティブ窓クラスが閉鎖・スクリーン座標・診断画像・キー操作を提供していても、それぞれの所有者に分けて判断できる。 [現行ネイティブ窓のAPI](../../apps/desktop/src/appearance/NativeAppKitWindow.h)

| 対象 | 独立ライブラリで扱う範囲 | Producer・保持型UI側の責務と開始時期 |
| --- | --- | --- |
| ファイルクリップボード・ダイアログ・保存 | 既存の3ライブラリを利用する。OSのファイル形式の照会と読取り、ネイティブパネルの開始と完了、単一ファイルの公開をそれぞれ扱う。 | 対象拡張子と挿入先、選択結果の適用、複数ファイルの順序・巻戻しをProducerが扱う。段階1で優先する。 [既存ライブラリの導入順](macos-post-juce-integration-plan.md#3-自作済みosサービスの導入) |
| ネイティブ窓と画面情報 | `windowhost` が窓種別、表示、親子関係、閉鎖要求、アクティブ状態、内容サイズ、ピクセルサイズと倍率を扱う。画面・座標変換や最小サイズなどは、初回の利用箇所に必要な分を追加する。 | 作業領域内の子文書の整列と重ね順、未保存確認の文言と判断、描画面、スクリーンショット、プラグインの内容は各ホストと製品が扱う。 [現行の浮動窓](../../apps/desktop/src/appearance/NativeFloatingPalette_mac.mm) |
| 窓に届く入力 | 最初は `windowhost` のネイティブビュー接続に沿って、マウス、ホイール、キーと修飾、フォーカス離脱、取消しをCのイベントへ変換する。複数の窓・描画ホストで独立利用できる契約が見えた時点で、別ライブラリにするか判断する。 | 保持型UIがヒット判定、キー操作の対象、ポップアップの入力捕捉を決める。ProducerがF1、文書切替、コマンド割当を決める。IMEと文字入力は別経路にし、ネイティブ編集欄にイベントを二重配送しない。 [保持型UIの入力境界](macos-retained-ui-design-notes.md#重ね順入力捕捉フォーカス) |
| ネイティブメニューとアプリの起動・終了 | OSメニューへ項目名、階層、チェック、無効状態、ショートカットを渡す接続を候補にする。`NSApplication` の起動、ファイルを開く通知、終了照会とイベントループは、複数アプリで共用する契約が見えた段階で検討する。 | 製品のコマンドモデルと、窓内メニューからOSメニューに切り替える条件を維持する。OSメニューの橋は項目更新と追跡中の状態を製品で照合してから切り出す。 [現行のOSメニュー](../../apps/desktop/src/appearance/AppKitMainMenu.h) · [アプリの起動・終了](../../apps/desktop/src/appearance/AppKitApplication.h) |
| カーソルとドラッグ＆ドロップ | 標準形状、画像とホットスポット、復帰を窓に付随する候補とする。OSとのファイルドロップを扱う場合は、ファイルURLの受渡し、許可操作、完了・取消しを独立した候補にする。 | 製品内の行移動やドック先の判定、描画するドラッグ像、文書の移動・複製をProducerが所有する。試作と製品で実際に共用できるケースが揃ったものから進める。 [カーソル](../../apps/desktop/src/appearance/AppKitCursor_mac.mm) · [ドラッグ像](../../apps/desktop/src/appearance/NativeDragPreview.h) |
| AXと文字入力 | プラットフォームへのAX公開は意味情報から変換するアダプターとし、第2OSでAccessKitなど既存ライブラリとの接続も比較する。独自描画の編集欄には `libimebridge` を使う。 | AXの役割・状態・矩形は保持型UIのフレームから供給する。標準のAppKit入力欄はネイティブの文字編集とIMEを使う。行メニューのAX検証と製品受入を先に進める。 [AXと各アダプターの設計](macos-retained-ui-design-notes.md#4-採用予定ライブラリとの接続) |
| OSシェルと印刷 | ゴミ箱などのシェル操作、印刷ジョブの提出・結果は、共用する利用箇所が確定したら別候補にする。 | Projectの複数項目を戻す処理、Helpの文書組版とページ作成は製品に置く。 [Projectファイル操作](../../apps/desktop/src/editors/ProjectFiles_mac.mm) · [Help印刷](../../apps/desktop/src/appearance/HelpPrint_mac.mm) |

AppKitはmacOSバックエンドで引き続き使う。既存のAppKitコンテンツや外部プラグインをつなぐため、型付きの借用ハンドルはmacOS専用ヘッダーに置く。製品アダプターに置くネイティブ接続は、呼び出す理由と所有者を記録する。

## 3. 窓管理ライブラリの工程

1. **独立版の作業用コピーを起点にする。** 別リポジトリへ移したメイン窓と親付き補助窓のCデモ、状態遷移テスト、AppKitの実窓テストを使う。OSのイベントループはホストが所有し、ライブラリはそのループに接続する。作成した窓を閉じる処理と、ホストが所有する内容ビューや入力欄の切離しの順序を明記する。 [現行試作のビルドとデモ](../../apps/window-host-prototype/README.md)
2. **C APIの契約を決める。** 共通ヘッダーは不透明ハンドルとCの値型で構成し、macOSなどの拡張ヘッダーでネイティブハンドルを借用できるようにする。フォーカス要求とOSが通知した実状態、論理サイズと実ピクセル数、閉鎖要求のIDと決定済み状態を分ける。UIスレッド、コールバック中に可能な操作、破棄後に通知が届いた場合の扱いも試験する。
3. **環境の差をAPI上で扱う。** 絶対位置、前面化、所有関係、ウィンドウモーダル、倍率通知などは、共通の最低限と照会可能な追加機能に分ける。Win32では `WM_CLOSE` と `WM_DPICHANGED` を使い、閉鎖の保留とDPI移動を実窓で照合する。Linux／Waylandは次の候補として `xdg-shell` の親子・ポップアップ・サイズ通知を確認し、同じ契約で提供できる範囲を決める。 [Win32の閉鎖要求](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close) · [Win32の倍率変更](https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged) · [xdg-shellプロトコル仕様のミラー](https://chromium.googlesource.com/external/anongit.freedesktop.org/git/wayland/wayland-protocols/%2B/e8f7d4ebbd3d85b174e965ad601d806a49238696/stable/xdg-shell/xdg-shell.xml)
4. **単独のconsumerで配布を試す。** ライブラリ単体の構成・ビルド・CTest、ヘッダーとCMakeターゲットの導入とエクスポート、別の最小CMake consumerからの `find_package` を確認する。READMEにバックエンド別の実装範囲とビルド・実行結果を記載する。テスト用バックエンドの結果と、実際のmacOS／Windowsでの結果を分ける。
5. **Producerで一箇所だけ使う。** 退役完了後、作業用コピーからビルドした静的ライブラリを接続し、既存の浮動Synth Statusを扱うC++アダプターで包む。ドックからの分離、親の最小化・復元、閉鎖と再表示、フォーカス、位置とサイズの保存・別起動を比較する。次にファイルダイアログとIMEが同じ窓・内容ビューを参照できることを独立接続試験で確かめる。 [Synth Statusの既存受入](../development/macos-juce-retirement-native-synth-palette-2026-12-04.md) · [接続試験の構成](../../apps/library-connection-tests/README.md)

後続のライブラリにも同じ区切りを適用する。まず既存ライブラリで要件を満たせるかを、このリポジトリの代表操作で照合する。自作する場合は、Producerをリンクせずに機能を再現できるCデモ、成功・取消し・失敗の試験、最小consumerを用意する。次の独立作業は `libwindowhost` の作業用コピーで、浮動Synth Statusに必要な機能を二窓デモと照合する。 [作業用コピーと完了後の反映](macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業)
