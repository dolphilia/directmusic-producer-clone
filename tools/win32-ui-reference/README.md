# Win32 Control Reference

Windows自身が描画するUI部品を、少量のサンプルデータで操作する開発用の見本。Win32 ANSI APIとOS同梱のCommon Controlsを使用する。画面上段にWindowsとComCtl32の版、DPI、色深度を表示する。

| 入口 | 確認できる状態 |
| --- | --- |
| 上段のツールバー | 通常・押下・チェック済み・無効・ツールチップ |
| Tree view／List view | 展開と折りたたみ、Treeの右クリックメニュー、選択とフォーカス移動、複数行選択、列の幅、スクロール |
| Input states | Tabとアクセスキー、入力欄、スピン、ドロップダウン、チェック、ラジオ、無効化 |
| Range controls | Trackbarと水平スクロールバーの操作、Progress barの更新 |
| Properties | ネイティブProperty Sheet。タブ切替、Apply、OK、Cancel |
| Open File／Colour | ネイティブ共通ダイアログ。色確定後のRGBはステータスバーに表示 |
| MDI Windows | 2つの子窓のフォーカス、最小化・最大化・復帰、WindowメニューのTile・Cascade |
| Docking | ツールバーの上下固定・浮動、ツリーの左右固定・浮動、Viewのチェックと無効項目 |

構築済みのVMでは、UTMの **Windows 98 SE - UI Reference** を起動し、デスクトップの **Win32 UI Reference** を開く。

### Dockingの操作

UTMの画面内をクリックしてPS/2マウスをキャプチャする。[UTMのClassic Windowsガイド](https://docs.getutm.app/guides/classic-windows/)

1. **Docking...** を開く。ツールバーの左端の持ち手を上段または下段へドラッグすると固定され、作業領域や本体の外へドロップすると小窓になる。
2. **Library** の見出しを左端または右端へドラッグすると固定され、中央では小窓になる。小窓のタイトルから固定領域へ戻せる。ドラッグ中の Esc で取り消せる。
3. **View** で Toolbar、Tree pane、Status bar の表示を切り替える。浮動窓の × で閉じた場合もチェックが外れる。**Dock** メニューからキーボードで所定の位置に戻せる。

タイトルバー、チェック付きメニュー、ボタンとツリーはWindows 98自身の描画。点線のプレビューとドロップ先の判定は見本のコードで実装している。

## ビルド

macOS上で [LLVM-MinGW 20260616 macOS Universal](https://github.com/mstorsjo/llvm-mingw/releases/tag/20260616) を展開し、リポジトリのルートで実行する。使用した配布のコミットは `170b7e1ec4ad1d9264e6ba320cd4d02f96299c60`、アーカイブのSHA-256は `2cab02a2e964bd4aae981150a45985d07c657cfa8d244959eb9e2dcc5eedd7b1`。

```sh
tools/win32-ui-reference/build-macos.sh /path/to/llvm-mingw/bin /path/to/output
```

`WIN32UI.EXE` と `win32-ui-reference.iso` が出力される。ISOをUTMのゲストのIDE CD/DVDに挿入し、ゲスト内から `WIN32UI.EXE` を開く。実行ファイルはx86のGUI用PEで、Cランタイムの追加インストールを必要としない。

Macの現行画面との照合箇所は[Windows 98のUI観測環境](../../docs/development/windows-98-ui-reference-2026-11-29.md)を参照。
