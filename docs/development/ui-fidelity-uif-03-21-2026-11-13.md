# UIF-03-21 Expression描画待機でのEscとUndo

## 原版の根拠と受入条件

- O。2曲線を含むSegmentのExpression空セル (624, 472) でInsertの後にEscを押しても、描画待機表示が残った。そこから (698, 500) へドラッグすると3本目が赤く選ばれ、既存のPBendとExpressionは青。確定後は `Curve 00:04.625`、Offset 00:00:04.653。図50で3本目の枠はx622〜689に見える。3本目の原版SGPと押下中のEscは未観測。[原版の手順](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#取消保存別プロセスでの確認) · [原版の確定直後](../../legacy/windows/docs/analysis/original-gui/figures/cc-50-post-escape-drag.jpg)
- O。Ctrl+Zで3本目とCurve欄が消え、Expressionの背景は灰色に戻る。Offsetは00:00:04.653のまま。再保存したSGPは2曲線を保存した時点と全バイト一致した。[原版のUndo後](../../legacy/windows/docs/analysis/original-gui/figures/cc-51-undo-extra.jpg)
- L。変更前のMacではEsc後も `Start 84, End` が残り、続くドラッグで開始7104 ticks、長さ1516 ticks、84→39のSineを追加できた。UndoでSGPは入力に戻り、Curve欄が消えたが、Expressionの淡黄色の背景が残った。[変更前のEsc後](../../local/evidence/ui-fidelity/UIF-03-21/before-escape.jpg) · [変更前のUndo](../../local/evidence/ui-fidelity/UIF-03-21/before-undo.jpg)

1. 1280 ptと900 ptで、ポインター押下前のEsc、待機表示と続くドラッグ、3本目の選択と既存2曲線を照合する。
2. Undo直後のレーンの色、Curve欄、カーソル位置を確認する。追加後とUndo後のSGPを比較し、既存2曲線と音符を確認する。
3. 別起動でUndo後の2曲線を確認し、SMFを入力時と比較する。

## 実装とReleaseでの照合

Undo／Redoで編集対象の選択を解除するとき、TimelineのCCレーンのフォーカスも外すようにした。描画待機中のEscとマウス入力の処理は既存の経路で照合した。[履歴操作の実装](../../apps/desktop/src/Main.cpp) · [Timelineの選択解除](../../apps/desktop/src/editors/Timeline.cpp) · [画面比較（左から原版、変更前、変更後。上段は追加、下段はUndo）](../../local/evidence/ui-fidelity/UIF-03-21/escape-undo-comparison.png)

原版は1280×752 px・96 DPI。MacはmacOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、4/4・120 BPM・150 pt／小節、Snap Grid、停止中。UIF-03-20の2曲線付きSGPを複製した。Expressionの空セルを選び、Option＋Returnの直後とEscの直後で、両幅とも `Start 84, End`、Offset 00:00:04.654、淡黄色のレーンを確認した。74 pt右・28 pt下へドラッグすると既存2曲線は青、3本目だけが赤く選択され、黒い枠とハンドル、`Curve 00:04.625` が出た。F11は3本目のSine、84→39を表示した。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-21/prepare.py) · [Esc直後](../../local/evidence/ui-fidelity/UIF-03-21/main-escape.jpg) · [900 ptの確定直後](../../local/evidence/ui-fidelity/UIF-03-21/narrow-added.jpg) · [3本目のProperties](../../local/evidence/ui-fidelity/UIF-03-21/main-properties.jpg)

Command＋Zの直後は両幅で3本目とCurve欄が消え、Expressionは灰色、Offsetは00:00:04.654のまま。F11はSegment Propertiesを表示した。狭幅のRedoでは3本目が青で復元され、再度Undoして元の2曲線を保存した。追加で変わったRIFFリーフは第1 Sequenceの `curl`。PChannelフィールド0に開始7104・終了8620・長さ1516 ticksのCC11が1件増えた。既存2曲線のバイト列と4音のリーフは入力に一致。両幅のUndo後のSGPと別起動後の無変更保存は入力、狭幅のRedoは追加時のSGPと全バイト一致した。[通常幅のUndo](../../local/evidence/ui-fidelity/UIF-03-21/main-undo.jpg) · [Undo後のProperties](../../local/evidence/ui-fidelity/UIF-03-21/main-undo-properties.jpg) · [狭幅のRedo](../../local/evidence/ui-fidelity/UIF-03-21/narrow-redo.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-21/verification.json)

3本のSMFでは既存の4音、596件のPitch Bend、64件のCC11に加えて、3本目のCC11が47件。7104 ticksで84、丸め後の39に8520 ticksで到達し、61440 ticksで0へResetした。Undo後の別起動では既存のPBend Linear 0→3071とExpression Sine 98→36を確認し、書き出したSMFは前ケースの2曲線のSMFと全バイト一致した。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルは検証済みのものと一致した。[別起動の2曲線](../../local/evidence/ui-fidelity/UIF-03-21/reopen-two.jpg) · [3本のSMF](../../local/evidence/ui-fidelity/UIF-03-21/main/Expression-after-Esc.mid) · [Undo後のSMF](../../local/evidence/ui-fidelity/UIF-03-21/main/Expression-after-Undo.mid) · [CTest](../../local/evidence/ui-fidelity/UIF-03-21/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-21/release-archive.sha256)

### 受入と残差

押下前のEsc後の待機、続く3本目の描画と選択、Undo後の灰色への復帰、保存と別起動を受入。原版画像の3本目の幅は約68 px、資料に記されたドラッグ距離をMacで使った結果は約74 pt。既存のドラッグ換算を使い、幅とOffsetの1 ms差を記録した。3本目の原版SGP、マウス押下中のEsc、実音の録音・聴取は未照合。[原版の3本目の枠](../../local/evidence/ui-fidelity/UIF-03-21/original-third-detail.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-21/accessibility.json)
