# 保持型UIの試作

Producerの主ビルドから独立したCMakeプロジェクト。製品で確認したメニュー切替と一覧の右クリックを小さな画面で再現し、スクロール領域やネイティブ入力欄をまたいだ描画と入力を確かめる。コマンドの結果はステータス行に表示する。

## 試す操作

1. `Track actions` をクリックするか、一覧の行を右クリックする。
2. `Paste options` をクリックするか、矢印キーで選んで右矢印を押す。`Merge` と `Overwrite` がAppKitの入力欄の上に表示される。
3. 重なった場所をクリックして `Overwrite` を確定する。ステータスが `Overwrite selected` に変わる。Escは子、親の順に閉じる。メニューの外をクリックすると閉じる。
4. 入力欄をクリックしてから `Track actions` を開き、Escで元の入力欄に戻る。矢印キーまたはTabでメニュー内を移動する。メニューを閉じた状態で一覧をスクロールし、先頭行が見出しの下でクリップされることを確認する。
5. 親子メニューを開いたまま窓を細くする。幅700 ptを下回るとPropertiesが一覧の上に移り、`Track actions` は右寄せになる。メニューは開いたまま新しい位置に追従する。
6. 親子メニューを開いた状態から、窓内の **View** を一度クリックする。`Scroll to last track` で一覧末尾に移動し、窓を細くした状態で最終行の右下を右クリックする。同じ行のメニューは、フォーカスがある状態でShift＋F10からも開ける。
7. `Track actions` から親子メニューをもう一度開き、macOSのメニューバーの **View** に切り替える。窓内の親子メニューが両方閉じる。
8. macOSの **View → Float Tree** で一覧と入力欄を浮動窓へ移す。浮動窓の一覧でも同じメニューを開ける。元の窓をクリックするかmacOSのメニューへ切り替えると、浮動窓のメニューが閉じる。
9. 浮動窓の入力欄を編集中に赤い閉じるボタンを押す。**Keep Open** で入力へ戻り、**Dock Tree** で元の窓へ移る。macOSの **View → Dock Tree** からも戻せる。

## 構成

- `ui.c` はC17の部品ツリー、配置済み矩形、クリップ、描画順、入力とフォーカスを管理する。メニューは開いた部品に結び付け、表示時に通常の部品ツリーより手前に並べる。ポインターの判定は同じフレームを手前から走査する。
- `scene_layout.c` はClayで上部バー、一覧の外枠、Propertiesと入力欄を配置し、矩形を `scene.c` へ返す。`scene.c` で保持型ツリーの親相対座標に変換する。一覧内のスクロールとメニューの配置は同じ部品ツリーで扱う。
- `scene.c` は試作用の部品とテーマを定義し、塗りと文字の命令を描画先へ渡す。`tests.c` は命令を記録するバックエンドを使う。
- `reskia_painter.c` は同じ命令をReskiaのRGBAバッファへ描く。`appkit.m` は通常面、実際の `NSTextField`、透明なメニュー面をこの順に重ねる。メニューを閉じた時は透明面を隠し、入力欄への入力を再開する。
- `menu_accessibility.m` は表示中の行メニューを、描画とヒット判定と同じ `UiFrame` からAppKitのアクセシビリティ要素へ変換する。項目名、有効状態、サブメニューとフォーカスを公開し、項目の操作をUIコアへ渡す。
- 通常面とメニュー面の画像を同じ `UiFrame` から準備し、必要な画像が揃った時点で入力とアクセシビリティを更新する。サイズと倍率が同じときは描画失敗前の画像を残し、再描画まで試作UIへの入力とメニューのアクセシビリティを止める。サイズまたは倍率が変わったときは画像・メニュー・ポインター捕捉を解除し、描画をやり直す。

試作はウィンドウ内のオーバーレイを対象とする。アクセシビリティ対応の範囲は表示中の行メニューとネイティブ入力欄。独立したポップアップ窓、一覧の行や見出しへのアクセシビリティ対応、他OSのGUIホストは後続。部品の上限は同時に生存する96件で、削除した部品の格納領域を再利用する。部品IDとポップアップを開いた回の識別子は、コンテキスト内で再利用しない。描画は全体更新。日本語の比較ラベルにはCoreTextで取得したフォールバック書体を使う。アプリのネイティブ入力欄ではAppKitが文字入力を管理する。

## ビルドと検証

リポジトリのルートから実行する。出力先は [外部ディスクの開発手順](../../docs/development/external-storage.md) に従い、専用ディレクトリを使う。`RETAINED_UI_CLAY_ROOT` には、C試作で取得済みのClay v0.14（`b25a31c1a152915cd7dd6796e6592273e5a10aac`）のソースディレクトリを指定する。構成時にヘッダーのSHA-256を照合する。

```sh
volume=/Volumes/RTL9210B-CG
work="$volume/directmusic-producer-clone"
build="$work/build/retained-ui-prototype-workspace-2026-12-04"
clay="$work/build/c-prototype-producer-cpu-only-release/_deps/producer_clay-src"
source=apps/retained-ui-prototype
df -P "$work/build"

cmake -S "$source" -B "$build/core" -DCMAKE_BUILD_TYPE=Release \
  -DRETAINED_UI_CLAY_ROOT="$clay"
cmake --build "$build/core"
ctest --test-dir "$build/core" --output-on-failure --no-tests=error
```

macOSのデモには、Producerと同じ固定Reskiaのヘッダーと対応するdylibを指定する。下記は調査時のチェックアウトとCPUビルドを使う例。

```sh
cmake -S "$source" -B "$build/appkit" -DCMAKE_BUILD_TYPE=Release \
  -DRETAINED_UI_CLAY_ROOT="$clay" \
  -DRETAINED_UI_MACOS_DEMO=ON \
  -DRETAINED_UI_RESKIA_ROOT="$(cd ../reskia && pwd)" \
  -DRETAINED_UI_RESKIA_LIBRARY="$work/build/c-prototype-reskia-cpu-release-verify/libreskia.dylib"
cmake --build "$build/appkit"
app="$build/appkit/Retained UI Prototype.app"
"$app/Contents/MacOS/Retained UI Prototype" --smoke-test
open "$app"
```

`--smoke-test` はAppKitのウィンドウを前面に出さず、親子メニューを開いたまま820×540 ptから640×460 ptに変更する。変更前後のAppKitの入力先、Reskiaの1×／2×の出力画素、窓内メニューの切替、右クリックとShift＋F10を確認する。`windowhost` が作成した補助窓へ同じ一覧を移し、キーウィンドウ離脱通知とAppKitメニュー開始コールバックでの閉鎖、閉鎖要求の取消し・承認後に入力欄へ戻ることも試験する。CTestの `retained_ui_two_windows` からも実行できる。デモは指定したReskiaビルドを参照する開発用アプリ。

同じ試験は、ドック・浮動の両方で、AX項目名・無効項目・サブメニューの展開状態、画面座標とヒット先、AX操作でのコマンド実行を確認する。Esc、操作の確定、窓の移動後に、以前のAX要素で操作が実行できないことも照合する。

### Project Treeの比較ケース

デモの実行ファイルに `--sort-tree` を渡すと英語、`--sort-tree-ja` を渡すと日本語の項目でProject Treeの比較ケースを起動する。行を右クリックするか、行へフォーカスを移してShift＋F10を押し、親メニューから **Sort Tree** を開く。**by Filename** と **by File Size** を切り替えると、既存の比較記録にある7件のSegmentが並べ替わる。`retained_ui_project_sort` は英語ドックと640 ptの日本語浮動で、親子メニューの寸法、1×／2×の枠・選択色・ラベル、左反転、チェック状態、AX操作、行の再生成による旧AX要素の失効を確認する。 [実窓と比較ケースの検証記録](../../docs/development/retained-ui-project-menu-and-native-operations-2026-12-05.md)

### 別リポジトリのライブラリを接続する

外部の `libwindowhost` と `libuicomponents` をCMakeで別々にビルド・インストールする。`libuicomponents` は固定コミットから展開したソースをビルドする。たとえば上と同じ `work` と専用の `build` を使う場合は、次の手順でパッケージを用意する。

```sh
revision=879210d7ca1afee7ed56f204c4bf31a8fdd02868
uic_source="$work/scratch/libuicomponents-$revision"
uic_build="$build/libuicomponents-$revision"
uic_package="$uic_build/install"
mkdir -p "$uic_source"
git -C ../libuicomponents archive --output="$uic_source.tar" "$revision" &&
  tar -xf "$uic_source.tar" -C "$uic_source" &&
  cmake -S "$uic_source" -B "$uic_build" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$uic_package" &&
  cmake --build "$uic_build" &&
  ctest --test-dir "$uic_build" --output-on-failure --no-tests=error &&
  cmake --install "$uic_build"
```

`windowhost_package` に `libwindowhost` 単独のインストール先を入れ、macOSデモの構成に次の引数を追加する。依頼0003の受入ではローカルチェックアウトの固定コミットを使用した。

```sh
-DRETAINED_UI_EXTERNAL_LIBRARIES=ON -DCMAKE_PREFIX_PATH="$uic_package;$windowhost_package"
```

外部構成では主窓と浮動窓を `windowhost::windowhost` で管理し、**Dock Tree** の操作を `uicomponents::widgets` から、描画命令を `uicomponents::classic` から受け取る。描画先は製品のReskiaアダプターを使う。二窓試験では、現行製品の `ClassicButtonPaint` と1×／2×の画素を比較し、マウス・Space・AXによるドック復帰も照合する。親子メニューとフレーム切替は独立試作のCコアを使う。 [固定版の受入記録](../../docs/development/retained-ui-uicomponents-classic-acceptance-2026-12-05.md)

**View → Test Settings…** の **Enable Workspace Toolbar** は、同じ外部構成で使える二値チェックボックスの試作。設定値はデモの実行中に保持する。`retained_ui_classic_checkbox`（`--checkbox-smoke-test`）で、`paintPropertyCheck` との1×／2×の画素比較、外部設定時の通知0回、マウス・Space・AXでの通知各1回、押下取消しを確認する。 [チェックボックスの受入記録](../../docs/development/retained-ui-uicomponents-checkbox-acceptance-2026-12-05.md)

**View → Test Metronome…** の **Record Only／All Playback** は、編集中の選択と実行中の確定値を持つラジオグループの試作。OKで確定し、EscまたはCancelで閉じる。`retained_ui_classic_radio`（`--radio-smoke-test`）で、`paintPropertyRadioButton` との1×／2×の画素比較、排他選択と通知回数、Esc後とOK後の開き直しを確認する。 [ラジオグループの受入記録](../../docs/development/retained-ui-uicomponents-radio-acceptance-2026-12-05.md)

設定の別プロセス復元も実行する場合は、外部構成に `-DRETAINED_UI_TEST_SCRATCH=<外部ディスク上の既存scratchディレクトリ>` を追加する。`retained_ui_settings_restart` が試験専用のplistを作り、書き込みと読み込みを別々のアプリプロセスで実行し、終了後にそのファイルを削除する。書き込み時にチェックボックスを有効にして **All Playback** を確定し、次の編集をEscで取り消す。読み込み時は両方の復元値と通知0回を照合する。
