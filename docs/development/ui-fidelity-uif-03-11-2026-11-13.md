# UIF-03-11 Sequenceのノート中央と左右端のポインター

## 原版の根拠と受入条件

- O。4/4、停止中、Snap Grid。横ズーム2段で小節幅は96から約150 px。D5は開始3648・長さ959 ticksで、図のx453〜500付近に見える。中央クリック後の四方向矢印、左右端の水平両矢印を確認。上端の形は撮影用のポインター表示と重なっていた。[操作記録](../../legacy/windows/docs/analysis/original-gui/seg-07-note-gestures.md) · [中央](../../legacy/windows/docs/analysis/original-gui/figures/note-06-center-cursor.jpg) · [右端](../../legacy/windows/docs/analysis/original-gui/figures/note-08-right-edge.jpg) · [左端](../../legacy/windows/docs/analysis/original-gui/figures/note-11-left-edge-stable.jpg)
- O。中央を右へ63 px、右端を右へ30 px、左端を左へ30 px動かした原版試行では、入力と保存後の2音の値が一致した。編集が確定する条件は未観測。全15図を目視し、後半のSnapと挿入は次のケースの資料にした。[原版の図版一覧](../../local/evidence/ui-fidelity/UIF-03-11/original.sha256)
- L。変更前のMacはJUCEのシステムポインターで四方向と水平を区別し、中央の63 ptのドラッグでD5のNote表示が00:02.375から00:03.125へ進んだ。アプリの採取画像には操作ツールのポインターが表示された。[変更前の中央](../../local/evidence/ui-fidelity/UIF-03-11/before-center.jpg) · [変更前の移動](../../local/evidence/ui-fidelity/UIF-03-11/before-center-drag.jpg)

1. 1280 ptと900 ptで小節幅150 ptにし、D5の中央・左右端でポインターの割り当てと選択を照合する。クリックを離しただけの状態も確認する。
2. 中央・右端・左端を別々にドラッグし、中央では長さ、右端では開始、左端では終了を保持することを保存値で確かめる。各Undoで入力SGPとの全バイト一致を確認する。
3. 編集した文書を別プロセスで開き、SMFと再演奏を照合する。原版で確定条件が分かっている範囲とMacの結果を記録する。

## 実装とReleaseでの照合

Sequenceノートのポインターに原版の図から描き起こした輪郭を使う。中央は白縁の黒い四方向矢印、左右端は黒縁の白い水平両矢印。22 pt四方の画像を2倍で描画し、中央をホットスポットにした。既存の判定範囲は左右端から最大5 ptで、短いノートは各端を幅の3分の1に制限する。クリックを離したときもノート上の位置に応じてポインターを選ぶ。[ポインターの実装](../../apps/desktop/src/editors/Timeline.cpp) · [実装の座標から描いた輪郭](../../local/evidence/ui-fidelity/UIF-03-11/mac-cursor-outlines.png)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、停止中。横ズームを96から150 pt／小節、縦ズームを1段上げ、4/4・Snap Grid・120 BPMで照合した。D5はPChannel 1、Velocity 100、論理時刻3072、オフセット576、物理開始3648 ticks。拡大後のD5は約47×11 pt。CUAの画像では操作ツールのポインターを採取した。Macのポインター割り当ては、製品ReleaseのCanvasに設定された画像を診断値で照合した。[拡大したMacの画面](../../local/evidence/ui-fidelity/UIF-03-11/main-zoom.jpg) · [合成手順](../../local/evidence/ui-fidelity/UIF-03-11/prepare.py) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-11/input.sha256)

両幅で、中央をクリックして離すと移動用、左端と右端では伸縮用の画像が割り当てられ、D5が赤になった。3地点ともクリックだけでは文書の変更表示が付かず、Note 00:02.375、Offset 00:00:00.000を保った。ノート外に移ると専用ポインターの割り当てが消えた。[中央の採取](../../local/evidence/ui-fidelity/UIF-03-11/main-center.jpg) · [右端の採取](../../local/evidence/ui-fidelity/UIF-03-11/main-right.jpg) · [左端の採取](../../local/evidence/ui-fidelity/UIF-03-11/narrow-left.jpg) · [割り当ての検査](../../local/evidence/ui-fidelity/UIF-03-11/verification.json)

| 操作 | 物理開始 → 終了（ticks） | 長さ（ticks） | Releaseでの観測（L） |
| --- | ---: | ---: | --- |
| 入力 | 3648 → 4607 | 959 | 2小節目のD5 |
| 中央を右へ63 pt | 4800 → 5759 | 959 | 長さを保持。Note 00:03.125。[1280 pt](../../local/evidence/ui-fidelity/UIF-03-11/main-move.jpg) |
| 右端を右へ30 pt | 3648 → 5184 | 1536 | 開始を保持。Note 00:02.375。[900 pt](../../local/evidence/ui-fidelity/UIF-03-11/narrow-resize-right.jpg) |
| 左端を左へ30 pt | 2880 → 4607 | 1727 | 終了を保持。Note 00:01.875。[900 pt](../../local/evidence/ui-fidelity/UIF-03-11/narrow-resize-left.jpg) |

各ドラッグはD5だけを赤い選択のまま確定し、音高・Velocity・PChannel・オフセットを保持した。3操作それぞれの両幅の保存物は全バイト一致し、各操作のUndo後の6ファイルはすべて入力SGPと一致した。C5と他のRIFFリーフ、ProjectとSegment2も入力に一致した。[保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-03-11/output.sha256) · [Undo後](../../local/evidence/ui-fidelity/UIF-03-11/narrow-undo-left.jpg)

中央移動後の保存物を別プロセスで開き、SMFのNote On／OffでC5の192→383、D5の4800→5759 ticksを確認した。48 kHzのCore Audio callbackで両音の発音区間に非ゼロフレームが増加し、停止後は0 voices。ReleaseビルドとCTest 144件が成功し、候補ZIPの実行ファイルが検証候補と一致した。[別起動](../../local/evidence/ui-fidelity/UIF-03-11/reopened-selected.jpg) · [SMF](../../local/evidence/ui-fidelity/UIF-03-11/reopen/Segment1.mid) · [callbackログ](../../local/evidence/ui-fidelity/UIF-03-11/playback.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-03-11/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-11/release-archive.sha256)

### 受入と残差

原版に沿うポインターの輪郭と割り当て、Macでの3操作とUndo・保存を受入。原版資料のドラッグ試行では値が維持され、中央・右端の解放後はノートが青に戻った。確定条件は保留し、Macでは既存の確定と選択保持を使った。OSが描いたMacのポインターと原版の押下中・上端の形状、実音の録音・聴取は今回未照合。[原版の図版](../../local/evidence/ui-fidelity/UIF-03-11/original-1.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-11/accessibility.json)
