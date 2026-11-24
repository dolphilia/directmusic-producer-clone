# UIF-06-15 Pattern PartのNote Color

## 原版と入力

O。SEG-14の図31・35を新たに目視し、図30を再確認した。391 × 200 pxのPartタブの下部中央にNote Color枠があり、上がUnselected...、下がSelected...。図35はSelected...から開いた日本語の「色の設定」で、基本色8列 × 6行、作成した色8列 × 2行、色の作成、OKとキャンセルが並ぶ。選択色は2行目左端の赤に枠が付き、調査ではキャンセルで戻った。[Partタブ](../../legacy/windows/docs/analysis/original-gui/figures/patcc-30-part-properties.jpg) · [ボタン付近](../../legacy/windows/docs/analysis/original-gui/figures/patcc-31-part-properties-moved.jpg) · [選択色のダイアログ](../../legacy/windows/docs/analysis/original-gui/figures/patcc-35-note-color.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#別プロセスでの復元と-part-タブ下部)

D。原版Helpは選択中と未選択のノートの色をそれぞれ変更できると説明する。取得済みの `data1.cab` から `MIDIStripMgr.dll` を展開し、実行せずに確認した。`ChooseColorA` を呼ぶ2経路（`0x43e905`、`0x43e9f0`）は別々の色を更新する。色を保持する表示設定から `pprc` へ転記する `0x42669e`〜`0x4266ad` と、`LIST pprl` の下に72バイトを書き出す `0x416b51`〜`0x416bac` を確認した。Windowsの `COLORREF` は `pprc` の先頭から+4がUnselected、+8がSelected。初期化する `0x413417`・`0x41341e` と原版のSSBirdの値はそれぞれ `0x00FF0A0A`（RGB `#0A0AFF`）、`0x000000FF`（RGB `#FF0000`）で一致した。QuickStartの旧版Styleには56バイトで同じ2フィールドがある。[原版Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/partproperties.htm) · [DLLの由来](ui-fidelity-uif-05-34-2026-11-14.md) · [検体のSHA-256](../../local/evidence/ui-fidelity/UIF-06-15/binary-reference.sha256) · [静的確認](../../local/evidence/ui-fidelity/UIF-06-15/midi-disasm.txt) · [旧Styleの来歴](ui-fidelity-uif-06-02-2026-11-15.md#原版と入力)

L。UIF-06-14の保存版を複製した。1280 ptではPChannel 13、900 ptでは同じPart GUIDを参照するPChannel 11のBird OtherとPatternを用意した。両方でSSBirdを停止中に開き、高音域まで鍵盤をスクロールして選択中・未選択のノートを比較した。比較対象のWindows図は1280 × 752 px、MacはmacOS 15.6.1のRetinaで1280 × 828 pt／900 × 730 pt。[SSBirdの来歴と共有入力](ui-fidelity-uif-06-14-2026-11-15.md#原版と入力) · [原版資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-15/reference.sha256)

## macOS Release版での表示と操作

L・I。修正前の浮動窓にはNote Colorの入口がなかった。391 × 200 ptの窓の下部中央に原版と同順の2ボタンを置き、Selected...を下端でクリックできる位置に収めた。Colorは260 × 372 ptで、基本色とカスタム色の行列、2行目左端の赤、色の作成とOK／Cancelを再現した。macOSのタイトルバーと英語のボタンを使う。図35の展開前を基準にし、展開後はMac版でRGBの直接入力と色域選択ができる513 × 372 ptのパネルを採用した。作成中のパレットは起動中に使い、確定したノート色を文書に保存する。[修正前](../../local/evidence/ui-fidelity/UIF-06-15/baseline-properties.jpg) · [1280 ptのPartタブ](../../local/evidence/ui-fidelity/UIF-06-15/wide-properties.jpg) · [赤の初期選択](../../local/evidence/ui-fidelity/UIF-06-15/wide-selected-initial.jpg) · [900 ptのカスタム色](../../local/evidence/ui-fidelity/UIF-06-15/narrow-custom-final.jpg)

L。1280 ptでは赤から矢印で黄へ移ってEsc、未選択色をクリックで選んでCancel。どちらも開いたボタンにフォーカスが戻り、22ファイルは全バイト一致した。Selectedを緑 `#00FF00` に、Unselectedを橙 `#FF8000` に確定し、選択を維持したままピアノロールが更新されることと、色ごとのUndo／Redoを確認した。900 ptではBird Otherでカスタム色 `#5F36C9` と選択色 `#FF00FF` を確定した。同じPartを使うPattern行の選択色は赤、未選択色は青のままだった。[取消し時のハッシュ](../../local/evidence/ui-fidelity/UIF-06-15/wide-cancelled-files.sha256) · [1280 ptの選択色と未選択色](../../local/evidence/ui-fidelity/UIF-06-15/wide-roll-after-colours.jpg) · [Undo後](../../local/evidence/ui-fidelity/UIF-06-15/wide-undo-selected.jpg) · [900 ptの共有2行](../../local/evidence/ui-fidelity/UIF-06-15/narrow-peer-selected.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-15/accessibility.json)

## 保存・別起動と残項目

L。別起動で1280 ptの緑・橙、900 ptのマゼンタ・カスタム色、共有先の赤・青を確認した。SGPの全差分は選択した参照の `pref/pprl/pprc` の色2欄内だけで、変化したバイトは1280 pt版で5、900 pt版で4。ノート、Part、参照GUIDと別の表示設定、他20ファイルを保持した。PROには対象SGPの更新情報が反映された。欠けている `pprc` の初期値と生成、黒の明示保存、既存56バイトの末尾・予約バイト、同じ参照中の2つ目の `pprl` の保持を形式単体で照合した。既存Styleのピアノロールも保存色を読む。Release CTest 145件成功。[カスタム色の別起動](../../local/evidence/ui-fidelity/UIF-06-15/narrow-reopened-unselected.jpg) · [独立検証](../../local/evidence/ui-fidelity/UIF-06-15/verification.json) · [形式単体の結果](../../local/evidence/ui-fidelity/UIF-06-15/format-probe.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-15/ctest-final.log)

UIF-06-15は表示・色選択・保存を修正して受入。Macの描画・編集対象は各PartRefの先頭のピアノロール表示。原版で色を確定・保存した動的比較、カスタムパネルの展開時の配置、同一PartRef内の複数表示の色編集は未照合。次はPartタブのInversion Boundariesを扱う。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
