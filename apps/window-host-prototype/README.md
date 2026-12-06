# Window Host Prototype

`windowhost` は、メインウィンドウとそれに属する補助ウィンドウを扱うC17ライブラリの試作です。公開C APIは `include/windowhost/windowhost.h`、試作のネイティブ実装はmacOSのAppKitです。このディレクトリを独立したCMakeプロジェクトとして構成できます。

## APIの責務

- ホストアプリがGUIとイベントループを起動し、メインスレッドからC APIを呼びます。ウィンドウ作成時は非表示で、表示・非表示とキーウィンドウ化は個別に要求できます。
- 補助窓は親の非表示・最小化に追従します。親が復帰すると、表示を要求した補助窓が再表示されます。親の閉鎖は子から順に処理し、各Cハンドルは呼び出し側が破棄します。
- 閉鎖要求はウィンドウに固有のIDで保留できます。保留中の再要求は同じIDを返し、決定済みのIDによる再応答はエラーになります。イベント内で即時応答するか、後でUIスレッドから応答します。
- 内容領域の論理サイズ、ピクセルサイズ、倍率を購読できます。`windowhost/macos.h` から借用した `NSView *` に描画ビューを接続できます。`NSWindow *` からシートを表示できます。ハンドルの所有とウィンドウのデリゲートはライブラリが管理します。

## macOSでビルドする

リポジトリのルートで実行します。CMake 3.24以上とmacOS SDKが必要です。

```sh
build=/Volumes/RTL9210B-CG/directmusic-producer-clone/build/window-host-prototype-2026-12-04
df -P "${build%/*}" | awk 'NR == 2 && $NF == "/Volumes/RTL9210B-CG" { ok = 1 } END { exit !ok }' &&
cmake -S apps/window-host-prototype -B "$build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 &&
cmake --build "$build" &&
ctest --test-dir "$build" --output-on-failure --no-tests=error &&
"$build/window_host_macos_smoke"
```

`window_host_lifecycle` は代替バックエンドを使うCテストです。`window_host_macos_smoke` はmacOSのログインセッションで透明なAppKit窓を使い、ネイティブの親子関係、サイズ、閉鎖経路を確認します。

## 二窓デモの操作

```sh
open "$build/Window Host Prototype.app"
```

1. **Show panel** と **Hide panel** で補助窓を切り替え、**Focus panel** と **Focus main window** でキーウィンドウを切り替えます。メイン窓を最小化・復元するとパネルが追従します。
2. **Resize main window** またはウィンドウ枠のドラッグで、論理サイズとピクセルサイズの表示を確認できます。複数の表示倍率がある環境では、画面間を移動して倍率の表示も確認できます。
3. メイン窓の入力欄に文字を入力し、赤い閉じるボタンを押します。確認シートで **Keep Open** を選ぶと入力欄へ戻ります。再度閉じる操作をして **Close** を選ぶと、補助窓と一緒に閉じます。補助窓の赤い閉じるボタンはパネルを非表示にします。
