# 自作Cライブラリの接続試験

Producerの製品ビルドから独立したmacOS用の試験プロジェクト。5ライブラリの確定コミットを展開して静的にビルドし、公開APIを直接呼ぶ。IMEとファイルダイアログには、`libwindowhost` が作成した `NSWindow` と内容ビューを渡す。

## ビルドと実行

CMake 3.24以上、macOS SDK、macOSのログインセッションが必要。確定コミットを持つGitリポジトリをProducerと同じ親ディレクトリに置く。展開済みの作業用コピーを試す場合は `PRODUCER_LOCAL_LIBRARIES_DIR` を指定する。 [コピー元と復元手順](../../docs/plans/macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業)

```sh
work=/Volumes/RTL9210B-CG/directmusic-producer-clone
build="$work/build/post-juce-local-libraries-2026-12-06/connections"
df -P "$work/build" | awk 'NR == 2 && $NF == "/Volumes/RTL9210B-CG" { ok = 1 } END { exit !ok }' &&
df -P "$work/scratch" | awk 'NR == 2 && $NF == "/Volumes/RTL9210B-CG" { ok = 1 } END { exit !ok }' &&
cmake -S apps/library-connection-tests -B "$build" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 -DCONNECTION_TEST_SCRATCH="$work/scratch" &&
cmake --build "$build" &&
ctest --test-dir "$build" --output-on-failure --no-tests=error
```

| 試験 | 確認する範囲 |
| --- | --- |
| `connection_atomic_save` | 日本語と空白を含む名前で新規保存し、RIFF形式の試験データを分割書き込みとヘッダー更新で置換する。公開前後の内容、取消し、作成競合、仮ファイルの掃除を照合する。 |
| `connection_clipboard` | macOSのファイルクリップボードの読み取りコンテキストを作成し、変更トークンとファイル形式の有無を問い合わせる。 |
| `connection_clipboard_transfer` | 試験専用の名前付きペーストボードに実ファイルURLを載せる。単一／複数の順序、日本語・空白、パスでの再読込、貼り付け先や内容が変わったときの結果の破棄を確認する。 |
| `connection_clipboard_policy` | 対応拡張子、対象外ファイルとの混在、アプリ内コピーの優先、読み取り待ち、Project・貼り付け先・コピー内容が変わった後の遅延応答と再試行を純Cで確認する。 |
| `connection_dialog_parent` | 非表示親窓の拒否、重複要求の拒否、表示予約中のOpenの取消し、親窓を閉じたときのSaveの取消しを確認する。メインスレッドで1回だけ通知されること、コールバック内の破棄と通知前の破棄を照合する。 |
| `connection_dialog_transfer_selected` | AppKitの選択応答を試験入力として、`libfiledialogbridge` からOpenのパスを受け取り、Saveのパスへ `libatomicwrite` で公開し、全バイトを照合する。 |
| `connection_dialog_transfer_cancel` | Saveの取消しと親窓の閉鎖を発生させ、試験ディレクトリに入力以外のファイルが現れないことを確認する。 |
| `connection_ime_host` | `windowhost` の内容ビューの子にAppKit用IMEクライアントを取り付け、非アクティブ時の入力遮断と、コンテキスト・サーフェス・窓の破棄順を照合する。 |
| `connection_windowhost_native_reference` | `libcocoa` 移行版ではAppKitを独立に参照し、補助窓の種別・座標、借用窓の既存デリゲート、閉鎖後に残ったデリゲートへの遅延通知を照合する。 |
| `connection_filedialogbridge_native_*` | `libcocoa` 移行版ではAppKitの応答を制御し、選択結果と型フィルター、取消しと遅延応答の競合、コールバック内からの再開始、親窓の閉鎖を6ケースで照合する。 |

自動試験はテスト専用の一時ディレクトリを `scratch` に作る。成功時は自分のファイルを削除する。ウィンドウは非表示または透明のまま動作する。一般クリップボードへのアクセスは形式と変更トークンの照会に限る。

## 明示的に起動する操作試験

Finderで試験用のファイルをコピーし、その絶対パスを指定する。複数ファイルの場合はクリップボードの項目順でパスを渡す。コンテキストの破棄後に結果のパスを照合する。

```sh
"$build/macos_connections" --clipboard-match "/absolute/path/to/テスト Segment.sgp"
```

実際のOpen／Saveを操作する場合は、下記を実行する。Openで `日本語 Input.sgp` を選び、同じフォルダーで既定名 `日本語 Output.sgp` のままSaveする。試験が選択されたパスと出力バイトを照合し、試験用のファイルを片づける。Cancel時は出力がないことを照合して終了する。

```sh
"$build/macos_connections" --dialog-transfer "$work/scratch"
```

同じ試験は `Producer File Dialog Test.app` からも起動できる。バンドルは構成時に指定した `CONNECTION_TEST_SCRATCH` を使う。

## 浮動Project Tree

AccessKit C 0.23.0の展開先を `ACCESSKIT_PREFIX` に設定し、同じCMake構成に `-DPRODUCER_BUILD_DESKTOP_PANEL_DEMO=ON -DCMAKE_PREFIX_PATH="$ACCESSKIT_PREFIX"` を追加する。作業用コピーの代わりに既定の固定コミットからも構成できる。 [AccessKit配布物](https://github.com/AccessKit/accesskit-c/releases/tag/0.23.0)

```sh
cmake --build "$build" --target desktop_panel_connection
open "$build/desktop_panel_connection.app"
ctest --test-dir "$build" --output-on-failure -R '^connection_desktop_panel(_accesskit)?$'
```

浮動窓を閉じたら親窓の「Show Project Tree」で開き直せる。「Update row swatch」は行内の色見本の矩形を更新する。浮動窓の「Open Row Menu」で無効項目とチェック状態を確認し、「Sort options」から子メニューを開く。Escを2回押すと起点の行に戻る。自動試験は表示した実ウィンドウで、画素、再表示、親窓の最小化と復元、子窓の閉鎖と再表示、フォーカス復帰を照合する。

macOSのCTestは試験アプリを一時ディレクトリにコピーし、アドホック署名してLaunchServicesから起動する。アプリが全試験と終了処理を完了したときのログで合否を判定する。 [浮動パネル試験の起動処理](run_macos_panel_test.sh)

macOSデモの既定は `libcocoa` のツリー接続。外部AXから行の `AXDisclosing` を設定し、`AXShowMenu` で同じ行のメニューを開ける。比較用のAccessKit接続は `open -n "$build/desktop_panel_connection.app" --args --accesskit` で起動する。

外部AXの検証には `desktop_panel_ax_reference` を使う。アクセシビリティアクセスが許可された端末で、起動したデモのプロセスIDと実行ファイルの絶対パスを渡す。AccessKit接続の比較では末尾に `--accesskit` を付ける。

```sh
cmake --build "$build" --target desktop_panel_ax_reference
"$build/desktop_panel_ax_reference" "$pid" "$app/Contents/MacOS/desktop_panel_connection"
```

### Windowsの独立デモ

Win32の実装を含む作業用コピーの絶対パスを `PRODUCER_LOCAL_LIBRARIES_DIR` に指定する。下記はWindows上のPowerShellで実行する。`$AccessKitPrefix` はAccessKit C 0.23.0の展開先、`$Libraries` は作業用コピーの絶対パス、`$Build` は試験の出力先を指す。AccessKitの配布物に含まれるアーキテクチャとツールチェーンを使う。

```powershell
cmake -S apps/library-connection-tests -B $Build `
  -DPRODUCER_BUILD_DESKTOP_PANEL_DEMO=ON `
  "-DPRODUCER_LOCAL_LIBRARIES_DIR=$Libraries" "-DCMAKE_PREFIX_PATH=$AccessKitPrefix"
cmake --build $Build --config Release --target desktop_panel_connection desktop_panel_uia_reference
ctest --test-dir $Build -C Release --output-on-failure -R '^connection_desktop_panel(_uia)?$'
```

Win32デモとmacOSデモは同じCの行メニュー、キーボード操作、論理矩形を使う。Windowsの対話セッションでは `desktop_panel_uia_reference` が同じデモを別プロセスで起動し、UI Automationから無効項目、チェック状態、子メニューの展開と折りたたみ、閉じた項目への遅延操作、Esc後のフォーカス復帰を照合する。ライブラリ単体のTreeItemと要素の画面上の矩形は `libaccessibilitybridge` 側の `accessibilitybridge_win32_test` で照合する。

## IMEの操作試験

前面にテスト窓を出せるときは、次のコマンドでAppKitのIMEクライアントに日本語の未確定文字列と確定文字列を送る。ウィンドウが前面にならない場合は15秒以内にタイトルバーをクリックする。未確定文字列を取り消した後の文書・選択・リビジョン、再入力後の確定、絵文字を含む選択範囲の換算、窓移動後の候補位置を照合する。

```sh
"$build/macos_connections" --ime-key-window
```
