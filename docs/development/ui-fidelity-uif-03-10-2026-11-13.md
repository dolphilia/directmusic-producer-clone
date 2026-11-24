# UIF-03-10 ステータスバーのNote時刻

## 原版の根拠と受入条件

- O。Noteは右側のElapsedとOffsetの左に出る。長いD5の単独選択と、そのままCtrl+Aで全選択した図では、Note 00:02.375とOffset 00:00:02.666を同時に表示する。矩形で2音を選んだ図はNote 00:00.125。空セルやルーラーだけを選ぶとNote欄は空く。[D5単独選択](../../legacy/windows/docs/analysis/original-gui/figures/sel-31-single-long-note.jpg) · [全選択](../../legacy/windows/docs/analysis/original-gui/figures/sel-35-select-all.jpg) · [矩形選択](../../legacy/windows/docs/analysis/original-gui/figures/sel-27-two-notes-rectangle.jpg)
- O。Merge直後のNoteは00:06.000、Cut直後に残るNoteは00:08.250、Overwrite直後のNoteは00:00.125。OverwriteとCutをUndoした各図ではNoteが空き、Offset 00:00:00.145が残る。OverwriteしたD5は論理時刻−384、オフセット576、物理開始192 ticks。[Merge](../../legacy/windows/docs/analysis/original-gui/figures/sel-40-paste-merge.jpg) · [CutとOverwriteの時刻欄](../../local/evidence/ui-fidelity/UIF-03-09/original-status.png) · [原版画像の抜粋](../../local/evidence/ui-fidelity/UIF-03-10/original-status.jpg)
- L。変更前のReleaseはステータスバー右側にElapsedとOffsetを表示する。[変更前のOverwrite](../../local/evidence/ui-fidelity/UIF-03-09/main-overwrite.jpg)

1. 1280 ptと900 ptでNote欄の位置と空欄を確認する。単独選択と全選択で物理開始時刻を表示し、Offsetは編集カーソルの時刻を保つ。
2. 同じ2音のMerge、5小節目のD5のCut、先頭へのOverwrite、2回のUndoで、Noteの更新・保持・消去を順に確認する。
3. 別文書への切替でNoteが混ざらないことを確認し、各編集後の保存物をUIF-03-09の固定値と照合する。

## 実装とReleaseでの照合

ステータスバーのElapsed左側にNote欄を追加した。原版の図70ではNoteの左端が826 px、幅120 px。Macは1280 pt幅で左端826 pt、幅118 pt、900 pt幅で左端446 pt。値が空のときはNoteの枠が消え、ElapsedとOffsetは同じ位置に残る。Noteの書式は分・秒・ミリ秒で、ノートの物理開始ticksを編集中のSegmentのテンポマップで換算する。[Macの時刻欄](../../local/evidence/ui-fidelity/UIF-03-10/mac-status.png) · [ステータスバーの実装](../../apps/desktop/src/Main.cpp)

ノートをクリックするとその時刻を表示し、全選択では直前に選んだノートを参照する。MergeとOverwriteでは選択に入った先頭のノートを参照する。Cut時は切り取るノートの開始位置を保持し、空セルを選ぶかUndoで選択を解除すると空欄に戻る。表示対象はアクティブなTimelineに従う。[Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、停止中。4/4、4グリッド、Snap Grid、96 pt／小節、120 BPM、PChannel 1。C5の物理開始は192 ticks、D5は3648 ticks。D5の論理時刻3072とオフセット576はUIF-03-09の合成素材に揃えた。[入力の生成手順](../../local/evidence/ui-fidelity/UIF-03-10/prepare.py) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-10/input.sha256)

| 操作 | Note | Offset | Releaseでの観測（L） |
| --- | --- | --- | --- |
| 矩形で2音を選択 | 00:00.125 | 00:00:00.000 | 1280 ptでC5とD5を囲み、先頭のC5の時刻を表示した。[矩形選択](../../local/evidence/ui-fidelity/UIF-03-10/main-lasso.jpg) |
| D5を選択して全選択 | 00:02.375 | 00:00:04.375 | 先に空セルでカーソルを6720 ticksへ置いた。D5の単独選択と全選択でNoteは同じ値。Offsetは空セルで指定した時刻を保持した。[単独選択](../../local/evidence/ui-fidelity/UIF-03-10/main-d5.jpg) · [全選択](../../local/evidence/ui-fidelity/UIF-03-10/main-select-all.jpg) |
| 4小節目にMerge | 00:06.000 | 00:00:06.000 | 貼り付いたC5の9216 ticksを表示した。[900 pt](../../local/evidence/ui-fidelity/UIF-03-10/narrow-merge.jpg) |
| 5小節目のD5をCut | 00:08.250 | 00:00:08.500 | D5の12672 ticksに対応するNoteを保持した。カーソルは13056 ticks。次に先頭付近の空セルを選ぶとNoteは空欄になった。[Cut直後](../../local/evidence/ui-fidelity/UIF-03-10/narrow-cut.jpg) · [空セル](../../local/evidence/ui-fidelity/UIF-03-10/main-paste-position.jpg) |
| 先頭のC5をOverwrite | 00:00.125 | 00:00:00.125 | D5の論理時刻−384にオフセット576を足した物理開始192 ticksを表示した。[1280 pt](../../local/evidence/ui-fidelity/UIF-03-10/main-overwrite.jpg) · [900 pt](../../local/evidence/ui-fidelity/UIF-03-10/narrow-overwrite.jpg) |
| OverwriteとCutをUndo | 空欄 | 00:00:00.125 | 1回目で3音、2回目で4音に戻り、両方のUndoでNote欄が空いた。カーソルは192 ticksを保持した。[1回目](../../local/evidence/ui-fidelity/UIF-03-10/main-undo-overwrite.jpg) · [2回目](../../local/evidence/ui-fidelity/UIF-03-10/narrow-undo-cut.jpg) |

1280 ptでD5を選んでSegment2へ切り替えるとNoteは空欄。Ctrl+TabでSegment1へ戻ると00:02.375が再表示された。900 ptではViewでStatus Barを隠すとNote・Elapsed・Offsetが消え、表示を戻すと選択中のD5の時刻を再表示した。[Segment2](../../local/evidence/ui-fidelity/UIF-03-10/main-segment2.jpg) · [Segment1に復帰](../../local/evidence/ui-fidelity/UIF-03-10/main-return.jpg) · [Status Bar再表示](../../local/evidence/ui-fidelity/UIF-03-10/narrow-status-restored.jpg)

両幅のMerge、Cut、Overwrite、2回のUndoの保存物はUIF-03-09の対応する素材に全バイト一致し、Segment2とProjectも入力に一致した。ReleaseビルドとCTest 144件が成功し、候補ZIPの実行ファイルが検証候補と一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-10/verification.json) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-03-10/output.sha256) · [CTest](../../local/evidence/ui-fidelity/UIF-03-10/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-10/release-archive.sha256)

### 受入と残差

停止中のNote欄の配置、選択・貼り付け・Cut・Undoでの値、文書切替を受入。原版のOffsetはCut直後に00:00:08.541、Overwrite直後に00:00:00.145。Macでは今回のグリッド位置の00:00:08.500と00:00:00.125を表示した。フォントと枠の描画にも差が残る。ドラッグ中や再生中のNote表示と、負の物理開始を持つピックアップは今回未照合。[原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-10/original.sha256) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-10/accessibility.json)
