# UIF-03-20 ノートとExpressionの選択切替

## 原版の根拠と受入条件

- O。Expression側のマイナスを押すと、両レーンが `PB, Expr` の1行に畳まれ、Curve欄が消える。時間領域のダブルクリックで2レーンが同じ順序で開き、両曲線は青、編集位置はクリック位置へ移る。図のOffsetは00:00:00.440。[原版の要約](../../legacy/windows/docs/analysis/original-gui/figures/cc-42-expression-minus.jpg) · [原版の再展開](../../legacy/windows/docs/analysis/original-gui/figures/cc-43-double-click-summary.jpg)
- O。D5をクリックするとD5が赤、2曲線は青。ロールの白鍵の行は淡黄色、ステータスは `Note 00:02.375` とOffset 00:00:02.706。次にExpressionの塗りをクリックするとD5は青に戻り、Expressionは淡黄色の行、赤い曲線と黒い枠・ハンドルに切り替わる。ステータスは `Curve 00:02.625` とOffset 00:00:02.986。[原版のD5選択](../../legacy/windows/docs/analysis/original-gui/figures/cc-45-note-selection.jpg) · [原版のExpression選択](../../legacy/windows/docs/analysis/original-gui/figures/cc-46-curve-selection.jpg)
- L。変更前のMacでは開閉と選択色、F11の対象を確認できた。畳んだ後もCurve欄が残り、再展開とD5選択後のOffsetはともに00:00:00.375。Expression選択後は00:00:02.875。原版画像の青い曲線より色が暗く、D5を選ぶと白鍵と黒鍵の両方の行が黄色くなった。[変更前の要約](../../local/evidence/ui-fidelity/UIF-03-20/before-collapsed.jpg) · [変更前のD5](../../local/evidence/ui-fidelity/UIF-03-20/before-note.jpg) · [変更前のExpression](../../local/evidence/ui-fidelity/UIF-03-20/before-returned-expression.jpg)

1. 1280 ptと900 ptで、Expression側からの折りたたみと `PB, Expr` のダブルクリック、選択・ステータスの解除、クリック位置のカーソルを確認する。
2. D5の中央とExpressionの塗りを順にクリックして、配色、ハンドル、Note／CurveとOffset、F11の対象を照合する。
3. 選択と開閉だけの保存を入力SGPと全バイト比較する。別起動でレーンを開き、2曲線と元の音符を確認する。

## 実装とReleaseでの照合

選択したCCを畳むと曲線の選択を解除し、ステータスとPropertiesを更新する。要約からのダブルクリックと、イベントをドラッグせずに単独クリックした場合は、クリック位置を編集カーソルに反映する。ノートや曲線の開始時刻はNote／Curve欄に表示する。原版JPEGの青に合わせてノートと曲線を描き、白鍵の行はロール選択時に淡黄色、黒鍵の行は淡い青紫にした。行境界の線は原版を参考に濃くした（I）。[Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp) · [選択の比較（左から原版、変更前、変更後）](../../local/evidence/ui-fidelity/UIF-03-20/selection-comparison.png)

原版は1280×752 px・96 DPI。MacはmacOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、4/4・120 BPM・150 pt／小節、Snap Grid、停止中。UIF-03-19の2曲線付きSGPを使用した。両幅でExpression側のマイナスを押すと22 ptの `PB, Expr` になり、Curve欄が消えた。要約の時間領域をダブルクリックすると、PBendとExpressionの順に各82 ptで開き、両曲線が青、Offsetが00:00:00.440になった。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-20/prepare.py) · [要約の比較](../../local/evidence/ui-fidelity/UIF-03-20/summary-comparison.png) · [900 ptでの再展開](../../local/evidence/ui-fidelity/UIF-03-20/narrow-expanded.jpg)

| クリック | 色と選択 | ステータス | F11で確認した値 |
| --- | --- | --- | --- |
| D5中央 | D5が赤、両曲線が青。白鍵側の行が淡黄色。 | Note 00:02.375、Offset 00:00:02.706 | Sequence Properties、D5、Velocity 85 |
| Expressionの塗り | D5とPBendが青、Expressionが淡黄色の行に赤い曲線と黒い8ハンドル。 | Curve 00:02.625、Offset 00:00:02.987 | 11 Expression Controller Curve Properties、Sine、98→36 |

狭幅では、D5の選択中にCCだけを畳み、右端ボタンで開いてもNoteの表示と選択を保った。D5を右へ20 ptドラッグするとGridで開始3648→4032 ticks、長さ959 ticks・Velocity 85。変更したRIFFリーフは第1 Sequenceの `evtl` で、Undo後に入力SGPと全バイト一致した。[通常幅のD5](../../local/evidence/ui-fidelity/UIF-03-20/main-note.jpg) · [狭幅のExpression](../../local/evidence/ui-fidelity/UIF-03-20/narrow-expression.jpg) · [D5のProperties](../../local/evidence/ui-fidelity/UIF-03-20/main-note-properties.jpg) · [ExpressionのProperties](../../local/evidence/ui-fidelity/UIF-03-20/narrow-expression-properties.jpg) · [ドラッグの回帰](../../local/evidence/ui-fidelity/UIF-03-20/narrow-note-moved.jpg)

選択と開閉だけを行った両幅の保存は入力と全バイト一致した。別プロセスで畳んだ状態が戻り、再展開からD5とExpressionへの切替を再確認した。PBendはLinearの0→3071、ExpressionはSineの98→36。別起動から書き出したSMFは前ケースのファイルと全バイト一致した。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルは検証済みのものと一致した。[別起動の要約](../../local/evidence/ui-fidelity/UIF-03-20/reopen-collapsed.jpg) · [別起動のPBend](../../local/evidence/ui-fidelity/UIF-03-20/reopen-pbend-properties.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-20/verification.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-20/main/Selection-check.mid) · [CTest](../../local/evidence/ui-fidelity/UIF-03-20/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-20/release-archive.sha256)

### 受入と残差

両レーンの開閉、D5とExpressionの選択切替、F11、保存と別起動を受入。配色は原版JPEGの採寸に基づく近似。Expression選択時のOffsetは原版00:00:02.986に対してMacは00:00:02.987。左欄の幅、フォント、CCラベルの切れ方には差が残る。原版の図45から図46までPropertiesを開いたまま切り替えた挙動と、実音の録音・聴取は未照合。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-20/accessibility.json)
