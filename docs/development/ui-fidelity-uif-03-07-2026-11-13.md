# UIF-03-07 SequenceのMerge後のUndoとRedo

## 原版の根拠と受入条件

- O。Merge直後のEditにUndo Insert Sequenceが出る。Undoで貼り付けた2音が消え、元の2音は青のまま。EditのRedo Insert Sequenceで4音が戻り、戻った2音も青。貼り付け先の位置線は同じ場所に残る。[Undoのメニュー](../../legacy/windows/docs/analysis/original-gui/figures/sel-42-edit-menu-undo.jpg) · [Undo後](../../legacy/windows/docs/analysis/original-gui/figures/sel-44-undo-stable.jpg) · [Redoのメニュー](../../legacy/windows/docs/analysis/original-gui/figures/sel-46-edit-menu-redo.jpg) · [Redo後](../../legacy/windows/docs/analysis/original-gui/figures/sel-52-menu-redo-stable.jpg)
- O。空グリッドにフォーカスを置いたCtrl+Z／Ctrl+Yでも2音→4音になり、縦線を保持した。EditをEscで閉じた直後のCtrl+YではRedoが働かなかった回がある。Undo後の保存物は貼り付け前、Redo後はMerge直後のファイルに全バイト一致した。[Ctrl+Z](../../legacy/windows/docs/analysis/original-gui/figures/sel-62-keyboard-undo-focused.jpg) · [Ctrl+Y](../../legacy/windows/docs/analysis/original-gui/figures/sel-63-keyboard-redo-focused.jpg) · [手順と保存値](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md#undo-と-redo)

- L。変更前のEditはJUCEの標準描画で、ポップアップ本体はメインウィンドウの採取画像とアクセシビリティ階層に含まれなかった。DeleteはSelect Allの手前、QuantizeとVelocityはInsertの手前だった。EditをEscで閉じた直後のCtrl+Yは変更前のReleaseでも有効だった。[変更前の採取](../../local/evidence/ui-fidelity/UIF-03-07/before-edit.jpg)

1. 同じ2音をMergeし、EditのUndo／Redoの名称、有効状態、描画を図42・46と照合する。Editから操作して、元の2音と復元した2音の色、編集カーソルを確認する。
2. EditをEscで閉じた直後と、空グリッドを明示的にクリックした後のCtrl+Z／Ctrl+Yを別々に試す。幅1280 ptと900 ptで操作に到達できることを確認する。
3. 各状態を保存し、貼り付け前／Merge後の固定素材と全バイトを比較する。別プロセスでRedo後の4音を開き、SMFの時刻と再演奏を照合する。

## 実装とReleaseでの照合

アプリ内のEditに、ViewとWindowで使っているメニュー描画を適用した。Undo／Redoの項目名とキーを列に揃え、選択可否を黒と灰色で表示する。原版の順序に沿って、Select AllをCut／Copy／Pasteの組に、DeleteをInsertと同じ組に置いた。Add Track(s)の前で区切り、Quantizeなどは下段に移した。Macの外枠は267×348 pt。原版の図42は256×253 px、図46は267×253 pxで、右側にキーが並ぶ。比較画像ではMac側も上部252 ptを採った。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-03-07/edit-comparison.png) · [実装](../../apps/desktop/src/Main.cpp)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化。UIF-03-06と同じ合成Projectを幅ごとに複製した。4/4、4グリッド、Snap Grid、96 pt／小節、120 BPM、PChannel 1、停止中。履歴が空の状態からC5・D5を4小節目先頭の9216 ticksにMergeした。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-07/input.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| Merge直後のEdit | Undo Insert Sequenceが有効、Redoが灰色。Undoで元の2音だけが青で残る。続くEditはRedo Insert Sequenceが有効、Undoが灰色。1280 ptはクリック、900 ptは下矢印とReturnで操作した。[Undoのメニュー](../../local/evidence/ui-fidelity/UIF-03-07/main-edit-undo.jpg) · [Redoのメニュー](../../local/evidence/ui-fidelity/UIF-03-07/narrow-edit-redo.jpg) |
| EditからRedo | 4音すべて青で戻った。両幅でUndo／Redoの間、編集カーソルは9216 ticks、Offsetは00:00:06.000を保持した。[Undo後](../../local/evidence/ui-fidelity/UIF-03-07/main-menu-undone.jpg) · [Redo後](../../local/evidence/ui-fidelity/UIF-03-07/narrow-menu-redone.jpg) |
| Esc直後のCtrl+Y | 1280 ptでEditからUndoし、再度Editを開いてEscで閉じた。Esc直後のアクセシビリティ記録にはフォーカス行が出ず、2音とカーソルを保持した。続くCtrl+Yで4音が青に戻った。[Esc後](../../local/evidence/ui-fidelity/UIF-03-07/main-after-escape.jpg) · [Ctrl+Y後](../../local/evidence/ui-fidelity/UIF-03-07/main-after-escape-ctrl-y.jpg) |
| 空グリッドからCtrl+Z／Ctrl+Y | 両幅で空グリッドにフォーカスを置いて実行し、2音→4音、全ノートの青表示、14400 ticksとOffset 00:00:09.375の保持を確認した。900 ptのUndo直後に右矢印を押すと、アクセシビリティ上のフォーカスはEditと表示された状態で、Timelineのカーソルが14592 ticksへ進んだ。左矢印で14400 ticksに戻してRedoした。[Ctrl+Z後](../../local/evidence/ui-fidelity/UIF-03-07/narrow-key-undone.jpg) · [右矢印後](../../local/evidence/ui-fidelity/UIF-03-07/narrow-after-undo-right.jpg) · [Ctrl+Y後](../../local/evidence/ui-fidelity/UIF-03-07/narrow-key-redone.jpg) |

両幅のEdit経由と900 ptのキー操作経由で保存したUndo後のファイルは貼り付け前の374 bytes、Redo後はMerge直後の414 bytesと全バイト一致。ProjectとSegment2も両コピーで入力と一致した。キー操作でRedoした文書を別プロセスで開くと4音が青で、SMFはUIF-03-06で読み取ったファイルと全バイト一致した。4音の開始は192・3648・9216・12672 ticks。先頭から再演奏し、48 kHzのCore Audio callbackで各音の発音区間に非ゼロ振幅を確認した。停止後は0 voices。ReleaseビルドとCTest 144件が成功し、候補ZIPの実行ファイルが検証候補と一致した。[保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-03-07/output.sha256) · [別起動](../../local/evidence/ui-fidelity/UIF-03-07/reopened.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-07/verification.json) · [callbackの採取ログ](../../local/evidence/ui-fidelity/UIF-03-07/playback.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-03-07/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-07/release-archive.sha256)

### 受入と残差

Mergeに対するEditとキーのUndo／Redo、選択色、カーソル、保存・復元を受入。原版の図46はMergeより前のUndo Change Sequenceが残る履歴で、合成入力はMergeだけを履歴に積んだ。図46ではPasteとSelect Allが灰色の回があり、Macではクリップボードと文書内のノートに応じて有効。原版でEsc直後にCtrl+Yが効かなかった条件は未特定で、Macでは変更前後ともRedoできた。Macのキー表記と追加項目、原版のDelete Track(s)、Offset表示の差は残る。原版の再実行、macOSのシステムメニューバー経由、実音の録音・聴取は今回未検証。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-07/accessibility.json) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-07/original.sha256)
