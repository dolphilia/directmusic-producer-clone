# UIF-06-22 リンク解除と独立したノート編集

## 原版の図と操作

O。図15の286×478 pxのメニューでは `Unlink Part Reference` が有効。`Delete Note(s)` は灰色で、解除項目は `Delete Pattern Part(s)` の下にある。図16では11と13の `L` が消え、第5小節のノートは両方で青く、同じ位置に残る。図17では第6小節のグリッド右端寄り `(579,510)` をクリックしてInsertした後、13だけに赤いノートが出る。原版調査の保存値はGrid index 20、Variation mask 1、長さ191クロック。11と13は別GUIDで、`ppfd` は両方0、各Partに230件の曲線がある。本文と図15〜17をコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と照合した。[原版の操作と保存](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#独立-part-とリンク済み-partref-を追加) · [図15](../../legacy/windows/docs/analysis/original-gui/figures/partf-15-unlink-menu.jpg) · [図16](../../legacy/windows/docs/analysis/original-gui/figures/partf-16-unlinked.jpg) · [図17](../../legacy/windows/docs/analysis/original-gui/figures/partf-17-independent-edit.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-22/reference.sha256)

D。同梱Helpは、右クリックの `Unlink Part Reference` で共有を解除した後は、それぞれの編集が独立すると説明する。リンク作成は新しいPartRefを追加するときの操作として説明されている。[原版Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/linkingparts.htm)

## macOS Release版の照合

L。UIF-06-21の保存版を使い、両幅で空の12を折りたたんだ。macOS 15.6.1のRetina撮影は1280／900 ptで2560×1656／1800×1460 px。原版の全体図は1280×752 px。1280 pt試行のメニュー外枠は画像上572×958 px（286×479 pt）。修正前はL13のノートを選んでから見出しを右クリックすると `Delete Note(s)` が有効で、解除すると11のノートだけ赤色が残った。13の鍵盤を縦に移動してから解除すると、スクロール値も16から既定の22へ戻った。[修正前のメニュー](../../local/evidence/ui-fidelity/UIF-06-22/baseline-menu.jpg) · [修正前の解除直後](../../local/evidence/ui-fidelity/UIF-06-22/baseline-unlinked-detail.png) · [修正前の鍵盤位置](../../local/evidence/ui-fidelity/UIF-06-22/baseline-pitch-reset.jpg)

L。1280 ptでは見出しの右クリック時にノートの選択を解除し、図15と同じ並びで `Unlink Part Reference` が有効、`Delete Note(s)` が無効になった。Escで閉じた時点ではL11・L13が残り、作業コピー22ファイルは入力と一致。次に確定すると `L` が消え、同じ第5小節のノートが双方で青く表示された。13のメニューを開き直すと解除は灰色。900 ptではノートを選んだままShift+F10、矢印、Returnで解除し、確定時に共有Partの選択も消えることを確認した。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-06-22/wide-menu.jpg) · [Esc後](../../local/evidence/ui-fidelity/UIF-06-22/wide-cancel.jpg) · [独立した13のメニュー](../../local/evidence/ui-fidelity/UIF-06-22/wide-independent-menu.jpg) · [900 ptの確定前フォーカス](../../local/evidence/ui-fidelity/UIF-06-22/narrow-menu-focus.jpg)

L。1280 ptでは縦位置16を解除、Undo、Redoで保持した。900 ptでは縦位置19で解除後、13を折りたたんでUndo／Redoしても開閉状態が保たれ、再展開した鍵盤は19だった。解除した時点では11・13に同じ27音が残った。続いて1グリッド6 ptのMac表示で、原版と同様に第6小節の最初のグリッドの右端寄りを選んだ。1280 ptは右クリックの `Insert Note`、900 ptはOption+Returnを使用。内蔵Pattern TrackのGridスナップでクリックを含むセルに入力し、クリック位置から同じグリッド幅だけ編集位置を進めた。両幅とも `Note 00:03.000`、`Offset 00:00:03.287` で、13だけに赤いノートが出た。Undo／Redoと別起動でも11・13を比較した。[鍵盤位置を保持](../../local/evidence/ui-fidelity/UIF-06-22/wide-pitch-held.jpg) · [折りたたんだまま解除をUndo](../../local/evidence/ui-fidelity/UIF-06-22/narrow-link-undo.jpg) · [解除直後](../../local/evidence/ui-fidelity/UIF-06-22/wide-unlinked.jpg) · [第6小節の入力](../../local/evidence/ui-fidelity/UIF-06-22/wide-edited.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-22/narrow-reopened.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-06-22/accessibility.json)

L。保存データは11・12・13が別GUID、`ppfd` は0／0／0。`pprc` は全表示で入力と一致した。11のPart全体と空の12を保持し、解除直後の13はGUID以外が元の11と一致した。編集後は13にだけGrid index 20、Variation 1、長さ191、offset 0の24バイトのノートが増え、11と13の230曲線は元のデータに一致した。両幅の13は同じ内容で各試行が新しいGUIDを発行した。解除Undoの保存は入力SGPと、挿入Undoの保存は解除直後のSGPとそれぞれ全バイト一致。他20ファイルを保持し、PROの差はSSBirdのサイズ・更新日時の欄だけだった。[保存と画素の検証](../../local/evidence/ui-fidelity/UIF-06-22/verification.json)

L。別プロセスでVariation 1を指定して再生準備し、試験用SMFを照合した。第5小節の音は11・13の両方に残り、増えたイベントはPChannel 13の3840 tickのNote Onと4031 tickのNote Offだけだった。両幅のSMFは全バイト一致。自動選択ではこの試行の13に追加音が乗らず、48 kHzの範囲WAVは入力版・両保存版とも172,800フレームで全バイト一致した。Release CTestは145件成功。[再生準備](../../local/evidence/ui-fidelity/UIF-06-22/route-probe.log) · [試験用SMF](../../local/evidence/ui-fidelity/UIF-06-22/wide-variation-1.mid) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-22/ctest-final.log)

## 受入と残項目

解除後の選択と鍵盤位置、クリックを含むグリッドへの挿入、13だけの編集と別起動を修正して受入。Grid以外のSnap設定は今回の原版照合範囲外。図17の `Offset 00:00:03.283` との差は表示上0.004秒。図15の `Merge Variations` は黒字で、Mac版の今回の単一Variationでは灰色だった。原版の保存実物と実行、13の実音、マウスポインターの輪郭は未照合。次は図18・19の折りたたんだ行のドラッグを扱う。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
