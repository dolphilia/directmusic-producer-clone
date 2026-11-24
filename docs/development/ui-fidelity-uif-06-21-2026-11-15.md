# UIF-06-21 リンクしたPattern Partのノート編集

## 原版の操作と保存値

O。図13ではL13の第5小節、C7の高さでInsertすると、短いノートが赤く選択される。画面の `Note 00:02.700` に対し `Offset 00:00:02.853`、縦の編集位置はノート右端付近にある。左端付近には細い横の両矢印が写る。図14では空の12を折りたたみ、L11とL13の同じ時刻のノートが両方赤い。原版調査による保存値はGrid index 18、Variation mask `0x00000001`、長さ191クロック。本文と図13・14をコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と照合した。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#独立-part-とリンク済み-partref-を追加) · [図13](../../legacy/windows/docs/analysis/original-gui/figures/partf-13-linked-note.jpg) · [図14](../../legacy/windows/docs/analysis/original-gui/figures/partf-14-shared-note.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-21/reference.sha256)

D。同梱Helpは、クリック後にInsertを押す方法と、目的の位置の右クリックから `Insert Note` を選ぶ方法を示す。挿入直後はノートが赤く選択され、入力マーカーは次の位置へ進む。`Snap To: Grid` の入力マーカーは1グリッド幅。左端ではStart Time Cursor、右端ではEnd Time Cursorが表示される。[入力方法](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/enteringnotesbyusingthemouseandcomputerkeyboard.htm) · [入力マーカー](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/insertionmarker.htm) · [Snap To](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/snapto.htm) · [ノート左端](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/starttimecursor.htm)

## macOS Release版の照合

L。UIF-06-20の保存版を1280／900 ptの作業コピーにした。macOS 15.6.1のRetina撮影は2560×1656／1800×1460 px、原版図13・14は1280×752 px。原版では1グリッド約14.7 px、Macでは6 ptで、第5小節の第3グリッドとC7の高さを揃えた。修正前は共有ノートを両側に表示したが、赤色はL13にだけ出て、カーソルは開始位置のまま。保存長は192クロックだった。[修正前の両参照](../../local/evidence/ui-fidelity/UIF-06-21/baseline-both.jpg) · [修正前の保存値](../../local/evidence/ui-fidelity/UIF-06-21/verification.json)

L。1280 ptではL13の入力位置を右クリックし、Escで取り消してから `Insert Note` を確定した。900 ptではクリック後にOption+Returnで挿入し、Undo・Redo後にEditの `Insert > Insert Note` でも同じ位置に挿入できた。両幅でL13の選択、入力マーカーが次のグリッドの5:1:576へ進むこと、`Note 00:02.700` と `Offset 00:02.850` を確認した。選択は同じPart GUIDを表示する行に反映し、各ピアノロールが表示中のVariationで絞る。空の12を折りたたむとL11とL13に赤いノートが見え、1280 ptでは上端に見える別のL11表示も同じ位置が赤かった。Undoで消え、Redoと別起動で青いノートに戻った。[右クリックの入口](../../local/evidence/ui-fidelity/UIF-06-21/wide-grid-menu.jpg) · [挿入直後](../../local/evidence/ui-fidelity/UIF-06-21/wide-insert.jpg) · [1280 ptの共有選択](../../local/evidence/ui-fidelity/UIF-06-21/wide-both.jpg) · [900 ptの共有選択](../../local/evidence/ui-fidelity/UIF-06-21/narrow-both.jpg) · [Editの挿入](../../local/evidence/ui-fidelity/UIF-06-21/narrow-edit-inserted.jpg) · [別起動の両参照](../../local/evidence/ui-fidelity/UIF-06-21/narrow-reopened.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-21/accessibility.json)

L。ノートの両端に横方向のリサイズカーソルを設定し、1280 ptでL13の左端を1グリッド戻した。両参照に反映され、保存値はGrid index 17、長さ383クロック、終点3647を保持。Undoで挿入時の長さに戻った。さらに挿入をUndoして保存すると入力SGPと全バイト一致した。左右の端のうち、この試行では左端の機能を検証した。[左端ドラッグ直後](../../local/evidence/ui-fidelity/UIF-06-21/wide-resized-start.jpg) · [保存値の照合](../../local/evidence/ui-fidelity/UIF-06-21/verification.json)

L。両幅の最終保存は全バイト一致した。11・13が共有するPartの末尾に24バイトのノートが1つ増え、Grid index 18、mask 1、長さ191、offset 0。元の26ノートと230曲線、空の12、PartRefの `prfc`・`ppfd`・`pprc` および他20ファイルを保持した。PROの差はSSBirdのサイズ・更新日時だけだった。新しいプロセスで保存版を読み、再生準備でVariation 1を指定すると開始3456 tick、長さ191、MIDI音高96が11と13の両方に出た。通常の自動選択では今回の新音は11に乗り、48 kHzの範囲書き出しは両幅で一致。入力との差が最初に現れたのは129,671フレーム目（0起算で約2.701秒）だった。[保存と画素・WAVの検証](../../local/evidence/ui-fidelity/UIF-06-21/verification.json) · [再生準備](../../local/evidence/ui-fidelity/UIF-06-21/route-probe.log)

## 受入と残項目

共有ノートの選択色、入力マーカーの前進、長さ、保存と別起動を修正して受入。Macでは既存の他トラックと同じOption+ReturnをInsert相当の入力にした。Release GUIの照合後、末尾を越えるグリッドの扱いを入力とマーカーで共通化した最終ビルドで、CTest 145件成功と同じ書き出しを確認した。原版のOffsetとの差は0.003秒。撮影結果からMacのマウスポインターの輪郭は比較できなかった。原版のSGP実物、押下中のカーソル、原版での再実行、実音の聴取は未照合。次は図15〜17でリンク解除後の編集を扱う。[最終Release CTest](../../local/evidence/ui-fidelity/UIF-06-21/ctest-checked.log) · [最終ビルドとWAVのハッシュ](../../local/evidence/ui-fidelity/UIF-06-21/checked.sha256) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
