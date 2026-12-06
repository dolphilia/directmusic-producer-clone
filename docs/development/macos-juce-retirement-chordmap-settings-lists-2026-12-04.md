# ToolGraph・ChordMap・Settingsの一覧

標準のToolGraph PChannel Group、ChordMapのPalette、Settingsの分類を共用の選択一覧へ移した。ToolGraphでは複数選択、グループの編集、割当表との両方向のスクロールを接続した。ChordMapではスクロールバーを隠したままグラフと位置を合わせ、ドラッグ像の起点に表示行の矩形を使う。[ToolGraph](../../apps/desktop/src/editors/ToolGraphEditor.cpp) · [ChordMap](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [Settings](../../apps/desktop/src/appearance/ApplicationSettings.cpp)

arm64署名済み実行ファイルは `eae5ab9b4fabad366123996e86fb3dd3b36fff3a1731c62b9c229ac76e468df2`、ZIPは `fa9b81d060dfc93b966d4755ea14909e00dc004b910617650c5a4c3e223177ee`。標準160件と比較159件のCTestが通過した。標準で `ListBox` を直接生成する翻訳単位は5から2へ減り、残るのは共用選択欄とContainerの一覧。`Viewport` は15から16へ増えた。標準リンクは `juce_graphics` 18入力と `juce_gui_basics` 5入力。描画専用59オブジェクトにJUCEヘッダー参照は0件だった。[候補と監査](../../local/juce-retirement-dec01/appkit-chordmap-settings-lists-signed.v6Fctu/)

- `Velocity Order.tgp` の48グループを英語1280 pt・2×で比較した。初期、複数選択、全選択、左右からのホイール、End、Homeの7状態で各326,040画素とAXは先行 `cd460bf8…` に一致した。最初の移行候補のホイールは行高に対して移動が短く、共用ビューポートの1ステップを行高に合わせて修正した。最終候補ではグループ6が216 pt、末尾の48が741 ptで、一覧と表および両候補で一致した。48→48–49の確定、Undo／Redo、別起動を確認し、TGPは両候補で `87cd725e91440af9ef0e567866690656fccfa433bc5d1720356af6b91f4650cf` だった。
- SettingsのGeneral、Experimental Features、Keyboard Shortcuts、Audio / MIDIを切り替えた。英語2×で各57,984画素とAXが先行と一致した。窓を移動し、Workspace Toolbarを切り替えて別起動から復元した。
- `EditMap.cdp` ではPaletteの `A# M` を選択し、ドラッグのEsc、ドロップ、Undo／Redo、保存を確認した。英語2×の5状態は各189,760画素とAXが先行と一致し、保存CDPは `472743a13fc773faed952dbe75dc9890472726606f39bfc6f4f7cfd3cd41c690`。日本語900 pt・1×では初回障害から復旧し、狭いグラフの表示範囲内へドロップした。同じ操作の保存CDPは両候補で `be5b56d44e6541d5d2d512cb8cb99ff5399c2e7ebc472b940490fb90883ba84e` だった。

署名候補265ファイルと検証資料517ファイルをCT2000X8へ保管し、ハッシュと展開後の署名を確認した。[試験資料](../../local/juce-retirement-dec01/appkit-chordmap-settings-lists-proof.C0OZlf/) · [保管台帳](../../local/external-storage/juce-retirement-chordmap-settings-lists-2026-12-04.tsv)
