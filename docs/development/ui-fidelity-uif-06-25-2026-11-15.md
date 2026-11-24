# UIF-06-25 新規Pattern PartのVariation別表示

## 原版の操作と保存値

O。図27〜29を1枚ずつ確認した。いずれも1280×752 px。画面の表示順10・11・11・12で、空のPChannel 12を展開するとVariation 1〜32と `No CC Tracks` が見える。3をダブルクリックして単独表示とし、第3小節のC5をクリックしてInsertを押すと、3が黒字に変わり、選択ノートは赤、ステータスは `Note 00:01.350`。4をダブルクリックするとノートは隠れ、3の黒字が残る。原版本文に記録された2保存の表示マスクは4と8。両方ともノートはGrid index 9、所属マスク4、長さ191クロックだった。本文と3図のハッシュを `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-part.md#新規-part-の-variation-と再生表示) · [図27](../../legacy/windows/docs/analysis/original-gui/figures/partf-27-empty-12.jpg) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/partf-28-new-note-var3.jpg) · [図29](../../legacy/windows/docs/analysis/original-gui/figures/partf-29-note-hidden-var4.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-25/reference.sha256)

D。原版同梱Helpは、ボタンの上下で表示状態、数字の白／黒でノートの有無を示す。ダブルクリックで単独表示またはその前の表示に戻り、新規Partは全32 Variationが選ばれている。保存した表示状態と通常演奏で使うVariationの有効状態はそれぞれ異なる役割を持つ。[同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/variationbuttons.htm)

## macOS Release版の照合

L。UIF-06-24でBird Editを10に移したProjectを幅ごとに複製した。修正前は3から4へのダブルクリックが履歴に2件入り、Undoを1回行うと3と4が同時に選ばれた。I。通常クリックの即時反映を保つため、同じボタンのダブルクリックは最初のクリックとUndo履歴を共有する設計とした。同じボタン、同じ文書リビジョン、同じ保存番号の場合に結合する。パターンの空Variationは表示状態にかかわらず白に近い数字、ノートありは黒字に揃えた。[修正前のUndo](../../local/evidence/ui-fidelity/UIF-06-25/baseline-undo4.jpg) · [Variationボタンの実装](../../apps/desktop/src/editors/Timeline.cpp#L1054) · [文書履歴の実装](../../modules/project/src/document.cpp#L131)

L。1280／900 ptとも、空の12で全32個の選択と `No CC Tracks` を確認した。3だけにして第3小節のC5を選び、1280 ptではOption+Return、900 ptでは右クリックの `Insert Note` で入力した。3が黒字になり、`Note 00:01.350` が表示された。900 ptの入力直後はC5の選択ノートが赤。4だけにするとノートが隠れ、3は黒字のまま。Undoを1回行うと3だけとノートが戻り、Redoで4だけと空のロールに戻った。3を再びダブルクリックして再表示し、保存した。両幅で3と4の保存版をそれぞれ別プロセスで開き、同じノートが3で見え、4で隠れることを照合した。[空の12](../../local/evidence/ui-fidelity/UIF-06-25/wide-empty.jpg) · [C5の挿入](../../local/evidence/ui-fidelity/UIF-06-25/narrow-note3.jpg) · [900 ptで3を復元](../../local/evidence/ui-fidelity/UIF-06-25/narrow-var3-reopened.jpg) · [900 ptで4を復元](../../local/evidence/ui-fidelity/UIF-06-25/narrow-var4-reopened.jpg) · [画面状態](../../local/evidence/ui-fidelity/UIF-06-25/accessibility.json) · [C5位置の画素照合](../../local/evidence/ui-fidelity/UIF-06-25/note-pixels.txt)

L。SGPは各幅とも、空のPartに24バイトのノートを1件追加した。Grid index 9、所属マスク4、長さ191、オフセット0。3と4の保存を相互比較した差はPChannel 12の `pprc` のマスクの1バイト。3へ戻したSGPは最初の3の保存と全バイト一致した。保存された参照順11・12・10、3つの独立GUID、他のPartのノート27／28件と曲線を保持。PROの更新はSSBirdのファイル日時とサイズだけで、他20ファイルは全バイト一致した。[保存の検証](../../local/evidence/ui-fidelity/UIF-06-25/verification.json)

L。通常のSegment書き出しは0〜4608 tick、48 kHzステレオ、172,800フレーム。表示3／4の4本は全バイト一致した。別に保存データを読み、Patternの選択を3に固定して演奏イベントを生成すると、PChannel 12にMIDIピッチ72、開始1728 tick、長さ191 tickのノートが1件。選択を4に固定すると0件。Release CTestは145件成功。[WAVの検証](../../local/evidence/ui-fidelity/UIF-06-25/verification.json) · [選択別の演奏イベント](../../local/evidence/ui-fidelity/UIF-06-25/route-probe.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-25/ctest-final.log)

## 受入と残項目

図27〜29の数字、ノートの表示・非表示、保存・復元を修正して受入。比較時の小節幅は原版約59 px、Mac 24 pt。Macは右の空白にもグリッドを描き、原版の図28・29には浮動Propertiesが写る。小節幅とロールの右端の描画は引き続き照合対象。原版の保存実物と実音は未照合。次は図30・31の再生中の赤字、位置線、自然終了を、幅ごとの3と4の保存版で確認する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
