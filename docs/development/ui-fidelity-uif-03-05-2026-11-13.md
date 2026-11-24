# UIF-03-05 Sequenceの全選択とメニューの有効状態

## 原版の根拠と受入条件

- O。4/4、約96 px／小節。ノートがまだないSequenceを右クリックすると、Cut、Copy、Paste、Select All、Delete Note(s)が灰色。Insert NoteとSnap Toは有効。[空のメニュー](../../legacy/windows/docs/analysis/original-gui/figures/sel-10-empty-sequence-menu.jpg)
- O。C5とD5を入力し、D5だけを選んで開くと、Cut、Copy、Select All、Delete Note(s)は有効でPasteは灰色。メニューを閉じてCtrl+Aを押すと両方が赤くなり、編集カーソルの縦線は同じ位置に残る。[D5選択中](../../legacy/windows/docs/analysis/original-gui/figures/sel-33-selected-note-menu.jpg) · [全選択](../../legacy/windows/docs/analysis/original-gui/figures/sel-35-select-all.jpg) · [手順と2音の保存値](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md#単独矩形全選択)
- L。変更前は右クリックでカーソルが空セルに移動し、独立したJUCEポップアップが開いた。メインウィンドウの採取画像とアクセシビリティ階層にはポップアップ本体が含まれなかった。コードではCanvas全体をポップアップの基準矩形とし、Sequenceメニューのラベルにキー表示を設定していなかった。[変更前の採取](../../local/evidence/ui-fidelity/UIF-03-05/before-empty.jpg)

1. クリップボードが空の別起動で、ノートなしとD5選択時の5項目の有効状態を照合する。
2. 右クリックした位置からメニューを操作し、Escで閉じた後のキー入力とメニュー項目からの全選択で、2音の選択色と編集カーソルを確認する。
3. 1280 ptと900 ptで項目の表示と到達を確認し、選択操作の前後で入力ファイルを照合する。

## 実装とReleaseでの照合

Sequenceの右クリック位置に、共通のProducerメニュー描画を使って開く。項目名とキーの列、無効色、区切り、子メニューの矢印を表示する。下に収まらない場合はクリック位置の上側に出す。Pasteの子メニューも同じ描画を使い、狭い本体幅では空いている左側に開いた。有効状態は既存のコマンド判定に従う。外枠は原版の図版が297×434 px、Macの採取結果が297×366 pt。Macは項目が少なく、フォントとキー表記も異なる。[メニューの比較](../../local/evidence/ui-fidelity/UIF-03-05/menu-comparison.png) · [実装](../../apps/desktop/src/editors/Timeline.cpp)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、停止中。UIF-03-03の空SequenceとUIF-03-04の2音入りSequenceを複製し、それぞれ新しいプロセスで起動した。4/4、4グリッド、Snap Grid、96 pt／小節、PChannel 1。C5は開始192・長さ191、D5は開始3648・長さ959で、Velocityは両方100。D5を選ぶ前に別のセルをクリックして、ノートとは離れた6528 ticksに編集カーソルを置いた。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-05/input.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 空のSequenceで右クリック | 両幅でCut、Copy、Paste、Select All、Delete Note(s)が灰色。Insert NoteとSnap Toは有効。Esc後にCommand+Aを押してもカーソルは6720 ticks、Offsetは00:00:04.375のまま。[1280 pt](../../local/evidence/ui-fidelity/UIF-03-05/after-empty.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-03-05/narrow-empty-menu.jpg) |
| D5だけを選んで右クリック | 両幅でCut、Copy、Select All、Delete Note(s)が有効、Pasteが灰色。Esc後はC5が青、D5が赤。[1280 pt](../../local/evidence/ui-fidelity/UIF-03-05/selected-menu.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-03-05/narrow-selected-menu.jpg) · [Esc後](../../local/evidence/ui-fidelity/UIF-03-05/selected-after-escape.jpg) |
| 全選択 | 1280 ptでCommand+AとCtrl+A、900 ptでメニューのSelect Allを実行。C5とD5が両方赤。カーソルの縦線とOffset 00:00:04.250を保持した。Command+Aの前後で診断値も6528 ticks、横位置0で一致した。[Command+A](../../local/evidence/ui-fidelity/UIF-03-05/command-select-all.jpg) · [Ctrl+A](../../local/evidence/ui-fidelity/UIF-03-05/control-select-all.jpg) · [メニュー経由](../../local/evidence/ui-fidelity/UIF-03-05/narrow-menu-select-all.jpg) |
| ノートがあるSequenceの空セル | 選択なし・コピー前はSelect Allだけが5項目の中で有効。2音をコピーするとPasteも有効になり、MergeとOverwriteを表示した。Escで閉じ、Segmentを保存して6ファイルのSHA-256が一致した。[コピー前](../../local/evidence/ui-fidelity/UIF-03-05/narrow-populated-unselected.jpg) · [Pasteの子メニュー](../../local/evidence/ui-fidelity/UIF-03-05/narrow-paste-modes.jpg) · [保存後](../../local/evidence/ui-fidelity/UIF-03-05/narrow-after-save.jpg) |

項目の描画色とアクセシビリティ階層、ノートの色、カーソルの縦線と診断値を検査した。ReleaseビルドとCTest 144件が成功し、候補ZIPの実行ファイルが検証候補と一致した。[検査結果](../../local/evidence/ui-fidelity/UIF-03-05/verification.json) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-05/accessibility.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-05/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-05/release-archive.sha256) · [変更ソースのSHA-256](../../local/evidence/ui-fidelity/UIF-03-05/changed-sources.sha256)

### 受入と残差

対象5項目の有効状態、Esc、全選択の色とカーソル位置を受入。Macのメニューは主要4操作にCommandキーを表示し、全選択では原版と同じCtrl+Aも通る。カーソル線はMacの青で表示する。原版のViews、Delete Sequence Part(s)、Delete Track(s)と、空のSequenceでも有効なQuantize／Edit Velocityは残差。Pasteの各方式による編集結果と履歴は後続ケースで照合する。原版の新規動作と実音は今回未検証。[原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-05/original.sha256)
