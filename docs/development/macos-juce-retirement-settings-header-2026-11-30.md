# Settingsのショートカット表見出し

2026-11-30。Settings → Keyboard ShortcutsのCommand・Shortcut列の文字、背景、下罫線、ホバーと押下を、標準Reskia Releaseで専用 `NSView` へ提示する。旧描画を選ぶ試作用の `PRODUCER_NATIVE_SETTINGS_HEADER` を削除した。ビューポートの水平移動では表枠でクリップする。表の行、カテゴリー、スクロールバー、ウィンドウと入力は既存経路。[設定の専用ビュー](../../apps/desktop/src/appearance/ApplicationSettings.cpp) · [共用の見出し描画](../../apps/desktop/src/appearance/ChoiceListPaint.cpp)

## 候補と操作

比較基準は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。先行試作の条件を引き継ぎ、`Start Length Proof.pro`（`1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204`）の別コピーを同じ物理画面の2×、メイン窓900 ptで開いた。英語設定は `c2319aaccc9d7c63aa793d6fabf6a9595acfd611ef8bba5968c4aa06c6b2ec12`、日本語設定は `7e14268088b1bb9fbd8b01e910501baf64ef8f6e2c8cb967db7125bdb094f807`。両候補にAppKit窓・Reskia外枠を有効化し、機器列挙を省く診断ライブラリを適用した。[先行試作](macos-juce-retirement-common-controls-2026-11-30.md)

1. Command＋, でSettingsを開き、Keyboard Shortcutsを選択する。Command列の通常、マウス移動、押下、解放を撮影する。
2. 水平スクロールバーの右矢印と左矢印で見出しを移動する。見出しが左のカテゴリー側へはみ出さず、右端のクリップが表枠と揃うことを照合する。
3. Generalに切り替えて見出しが消え、Keyboard Shortcutsへ戻して見出しと行が再表示されることを照合する。Closeで元の画面へ戻り、Project一式のハッシュを比較する。

試作 `96eb261f…` で標準経路に切り替え、`4af01d28…` で水平スクロール中も左端を表枠でクリップした。英語の字形幅は90→91 px、日本語はこの時点で83→70 pxだったため、日本語の見出しの文字サイズを比較基準に合わせた。

照合候補は `a028ab7fa2666b00eef8210c7a54938e747a4c99d4b90ca746a40283c4f4daf4`。ad hoc署名arm64 ZIP `672a158009c0ac81cfe6233fd1ac32e5c2a4d17d0fc03c939d378bf18b6a632a` を空の場所へ展開して署名を照合した。標準Releaseの全160 CTest、先に構成したReskiaなしの比較ビルドの159 CTestが成功した。

日英の操作で、先行と試作の初期AX、Command列の通常・ホバー・押下・解放の代表色、横スクロール後の見出し左側の余白が一致した。初期の見出し33,516画素中、英語は938画素、日本語は1,404画素にRGB差があった。文字幅は英語90→91 px、日本語83→83 px。Generalに切り替えた画面の同じ領域は全画素一致した。先行候補に出る `Table header background` と `Table header columns` のログは、照合候補の通常・診断・失敗試験で0件。操作前後のProject3ファイルは全バイト一致した。

`--snapshot-settings` の英語の診断PNGは1228×620 px、`79cc008c7543389d777faa6a621994e078d9e8e37f9cfff26a3ad71043731502`。英語の横スクロール後の画面は `ba7f2d1f97c27a99ff75e43dd8573f690cf85e7e56fa4f79c53963bcf2ca9a7d`、日本語の初期画面は `eff1b788e97e043576a5f059d55ba32d67a9532f1c6ccb6a45ba1c1314427968`。`PRODUCER_SETTINGS_HEADER_SURFACE_FAILURE=initial` のAppKit状態表示は `b75af941d48c266c69e36c7643704d143d2f6551248d7fcff83d3708520ee7b8`。復旧後に見出しの押下、横スクロール、ページ切替、閉鎖を再試験した。

証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補は `settings-header-japanese/`、操作は `settings-header-tests/accept.zsh`、比較は `clipping-reference-{en,ja}/`、通常・診断・失敗の証拠は `final-{en,ja,failure}/`、画素測定は `final-{en,ja}-pixels.json`。1×と倍率の異なる物理画面間の移動は後続候補に引き継ぐ。

## 次のToolGraph見出し

先行候補の英語1280 pt・2×で、Treeから `Container ToolGraph Proof.pro` の `Velocity Order.tgp` を開いた。Velocity Tool 2の見出しを押し、Tool 1より左へドラッグした。押下PNGは `156a00f1837938211f83b59d9b8681ecbc2b86283e812f3c8fb92e4857bf04b6`、ドラッグ中は `c3fab3df455d465c2a938d8538d4226bc033953c3bbbcc3a831ded56c1a052aa`。Tool 2、Tool 1の順序、割当セル、Undo／Redoを照合した。保存TGPは `d7639b61b65bc2b4fa55aa590bd5653759d0b59d0e39dfd2b2cd276509059814`。別プロセスで同じ順序と保存バイト列を再確認した。採取場所は `document-info-tests/reference-en-toolgraph-heading-baseline/headings/` と `reference-en-toolgraph-heading-reopened/reopened/`。次は列の通常描画と、JUCEが見出しのスナップショットを使って提示するドラッグ像を専用ビューへ移す。[ToolGraphの見出しとドラッグの既存試験](reconstruction-gui-toolgraph-2026-11-12.md) · [次の移行入口](../../apps/desktop/src/editors/ToolGraphEditor.cpp)
