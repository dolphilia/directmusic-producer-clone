# ToolGraphとAudioPathのPalette一覧

標準のTool PaletteとEffect Paletteを共用選択一覧に移した。行の選択、AX、Return・ダブルクリック、ツールチップ、ドラッグ開始とプレビューの位置を表示中の行に接続した。既存のAppKitドラッグパネルとReskiaの描画を使う。見出しは共用の読取り表示部品に移した。[ToolGraph](../../apps/desktop/src/editors/ToolGraphEditor.cpp) · [AudioPath](../../apps/desktop/src/editors/AudioPathEditor.cpp)

arm64署名済み実行ファイルは `8f82e280d9dff61eb4b81b32efa4819c770d5bcbe71d6a625c5829303f80b37e`、ZIPは `d2548305424f267830cc5580aa798aceeddc5b1b638161c668157ce1181d2dcc`。標準160件、比較159件のCTestが通過した。標準の直接 `ListBox` 生成参照を持つ翻訳単位は7から6へ減り、`Viewport` 参照を持つ翻訳単位は12から14へ増えた。標準リンクの `juce_graphics` 18入力と `juce_gui_basics` 5入力を確認した。[候補と監査](../../local/juce-retirement-dec01/appkit-designer-palettes-signed.wIBfLv/)

- `Velocity Order.tgp` の英語1280 pt・2×でPaletteの30,912画素とAXは先行 `80ab41e6…` と一致した。Escと枠外リリースでは入力のハッシュを保持した。割当表へのドロップ、Undo／Redo、別起動で、先頭のVelocity Tool 3とPChannel 1のOnを確認した。Returnとダブルクリックでは末尾へ挿入した。保存TGPは先行と同じ `4252000392d348f332979db1654b9b8d055d41c43a47ce40bbe98f9a9f2d2030`。ドラッグ診断PNGも一致し、326×44 px、SHA-256は `139ff97ce8bcaa85c207c031b4b716400350ed3ebd9ccfb2698bf8b1ad5170eb`。
- `Path Study.aup` の英語1280 pt・2×でPaletteの446,400画素とAXは先行と一致した。AECのドラッグは無効で、WavesReverbのドラッグはEscと枠外リリースで取り消せた。ドロップ後、`WavesReverb1` を確定し、Undo／Redoと保存を照合した。別起動で同じAUPを読み、ダブルクリックで次の既定名 `WavesReverb2` を確認した。FileOutputのReturnは `FileOutput1` を表示し、取消しで保存値を保持した。保存AUPは先行と同じ `f4d4608333b49e16e719117da3d07b7f1499668414b41d9bb21a2292a08885e5`。WavesReverbのドラッグ診断PNGも一致し、SHA-256は `02cd604940593d0d4381c2e1f1446dd4a92df325c5b7937e9454599f861e5168`。

この候補は画面操作、診断PNG、履歴と保存値を比較した。最初のAudioPathの試行は旧ダイアログを対象にAXを探して停止した。Core Graphicsで確認したシートの矩形と主窓配下のAXを使い、ドロップ、Returnと別起動を両候補で完了した。署名候補265ファイルと試験資料635ファイルをCT2000X8へ保管し、ハッシュと署名を確認した。[試験資料](../../local/juce-retirement-dec01/appkit-designer-palettes-proof.wMeJ8R/) · [保管台帳](../../local/external-storage/juce-retirement-designer-palettes-2026-12-04.tsv)
