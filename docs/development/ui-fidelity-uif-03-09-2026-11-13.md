# UIF-03-09 SequenceのCutとOverwrite

## 原版の根拠と受入条件

- O。Merge後の4音から5小節目のD5をCtrl+Xで切り取ると3音になる。1小節目の短いC5と同じグリッド位置の別の音高の行からPaste → Overwriteを選ぶと、C5が消え、長いD5が赤で入る。残る2音は青。[Cut後](../../legacy/windows/docs/analysis/original-gui/figures/sel-65-cut-one-note.jpg) · [Overwrite後](../../legacy/windows/docs/analysis/original-gui/figures/sel-70-overwrite.jpg)
- O。置換されたD5の保存値は論理時刻−384、オフセット576、物理時刻192、長さ959、Velocity 100、PChannelフィールド0。最初のUndoでCut直後の3音、次のUndoでMerge後の4音に戻り、最後の保存物はMerge直後と全バイト一致した。[1回目のUndo](../../legacy/windows/docs/analysis/original-gui/figures/sel-72-undo-overwrite.jpg) · [2回目のUndo](../../legacy/windows/docs/analysis/original-gui/figures/sel-73-undo-cut.jpg) · [原版の保存値](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md#保存値の照合)
- L。先行再構築で同じ物理時刻とオフセット、各Undoの全バイト一致を確認した。今回の合成素材はUIF-03-08の4音を使い、D5の物理時刻を保ったまま、先行照合と同じオフセット576を両方のD5に設定する。[先行再構築の記録](reconstruction-gui-note-editing-2026-11-11.md) · [合成手順](../../local/evidence/ui-fidelity/UIF-03-09/prepare.py)

1. 1280 ptと900 ptのRelease GUIで5小節目のD5だけをCutする。残る3音を確認し、1小節目のC5と同じ時刻にある別の音高の空セルからPaste → Overwriteへ進む。Esc後の3音と、確定後の青・赤の表示を照合する。
2. Cut、Overwrite、1回目と2回目のUndoをそれぞれ保存し、物理・論理時刻、オフセット、音高、長さ、Velocity、PChannel、他のRIFFデータ、別文書とProjectを照合する。
3. Overwriteの保存物を別プロセスで開き、3音の表示と再演奏、SMFのNote On／Offを照合する。

## Releaseでの照合

UIF-03-08と同じReleaseを使用。macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化。原版の図65・70・72・73は1280×752 px。Macは4/4、4グリッド、Snap Grid、96 pt／小節、120 BPM、PChannel 1、停止中。両幅の試験は4音の同じ固定素材を別プロセスで開いた。[初期素材のSHA-256](../../local/evidence/ui-fidelity/UIF-03-09/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-03-08/release-archive.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 5小節目のD5を切り取る | 編集カーソルを13056 ticksに置き、物理開始12672のD5を単独選択した。1280 ptはCtrl+X、900 ptはD5の右クリックメニューのCutで実行。D5だけが消え、他の3音は青で残り、カーソルは13056 ticksを保持した。[単独選択](../../local/evidence/ui-fidelity/UIF-03-09/main-d5-selected.jpg) · [1280 ptのCut後](../../local/evidence/ui-fidelity/UIF-03-09/main-cut.jpg) · [900 ptのCut](../../local/evidence/ui-fidelity/UIF-03-09/narrow-cut-menu.jpg) |
| 貼り付け先を指定してEsc | 先頭のC5と同じ192 ticksで、1280 ptはB4、900 ptはA4の空セルを右クリック。PasteにはMergeとOverwriteが出た。Escで閉じると3音と192 ticksを保持した。[子メニュー](../../local/evidence/ui-fidelity/UIF-03-09/main-modes.jpg) · [Esc後](../../local/evidence/ui-fidelity/UIF-03-09/main-cancelled.jpg) |
| Overwriteを確定 | 1280 ptはクリック、900 ptは下矢印とReturnでOverwriteを確定した。C5が消え、192 ticksに長さ959のD5が赤で入り、残るD5とC5は青。物理時刻はクリックした行の音高と無関係に192 ticksで、D5の音高を保持した。[1280 pt](../../local/evidence/ui-fidelity/UIF-03-09/main-overwrite.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-03-09/narrow-overwrite.jpg) · [原版とMacの比較](../../local/evidence/ui-fidelity/UIF-03-09/overwrite-comparison.png) |
| 1回目・2回目のUndo | 1280 ptではCtrl+Zを2回、900 ptではEditのUndo Overwrite SequenceとUndo Cut Sequenceを順に使った。1回目で先頭の短いC5が青で戻り、5小節目のD5は空き。2回目で5小節目のD5も青で戻った。どちらのUndoでもカーソルは192 ticksを保持した。[1回目](../../local/evidence/ui-fidelity/UIF-03-09/main-undo-overwrite.jpg) · [2回目](../../local/evidence/ui-fidelity/UIF-03-09/narrow-undo-cut.jpg) |

Cut後とOverwrite後のファイルは394 bytes。各段階で両幅の保存物が全バイト一致した。1回目のUndoはCut後のファイル、2回目は合成したMerge後の414 bytesと全バイト一致した。RIFFリーフのうちバイト列が変わったのは`evtl`だけだった。`guid`、`segh`、`tims`、`curl`などの他のリーフ、別文書のSegment2とProjectは入力と一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-09/verification.json) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-03-09/output.sha256)

| Overwrite後のノート | 論理時刻 | オフセット | 物理時刻 | 長さ | SMFのNote On → Off |
| --- | ---: | ---: | ---: | ---: | ---: |
| D5（MIDI 62） | −384 | 576 | 192 | 959 | 192 → 1151 |
| D5（MIDI 62） | 3072 | 576 | 3648 | 959 | 3648 → 4607 |
| C5（MIDI 60） | 9216 | 0 | 9216 | 191 | 9216 → 9407 |

時刻と長さはticks。全音Velocity 100、PChannelフィールド0。Overwriteの保存物を別プロセスで開き、3音の青表示と768 PPQのSMFを照合した。先頭から再演奏し、48 kHzのCore Audio callbackで3音の各発音区間に非ゼロフレームが増え、5小節目で増加がないことを確認した。停止後は0 voices。ReleaseビルドとCTest 144件が成功した。[別起動](../../local/evidence/ui-fidelity/UIF-03-09/reopened.jpg) · [SMF](../../local/evidence/ui-fidelity/UIF-03-09/reopen/Segment1.mid) · [callbackログ](../../local/evidence/ui-fidelity/UIF-03-09/playback.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-03-09/ctest-release.log)

### 受入と残差

CutとOverwrite、選択色、2回のUndo、保存・再演奏を既存実装で受入。原版のNote欄はCut直後に00:08.250、Overwrite直後に00:00.125を表示し、Undo後は空欄。Macにはこの欄がない。Overwrite後の原版のOffsetは00:00:00.145で、Macはグリッド位置の00:00:00.125を表示する。Note欄はUIF-03-10で照合する。原版での部分重複・クリップ終端・別トラックや文書への貼り付け、実音の録音・聴取は今回未検証。[原版のステータス表示](../../local/evidence/ui-fidelity/UIF-03-09/original-status.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-09/accessibility.json)
