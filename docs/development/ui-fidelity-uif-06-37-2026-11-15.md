# UIF-06-37 マーカーの複数選択と混在値

## 原版の図と入力

O。図21〜23を個別に目視した。図21は13の第4・5小節をCtrl+Aで選んだ状態で、Enter、Exit、Exit側のChord Change、Variation 1が黒いチェック、Enter側のChord ChangeとVariation 2が灰色。原版記録では第5小節を選び直して右へドラッグしたあとも、第5小節先頭とマーカーの保存値は同じだった。図22には複数選択時のPropertiesと `Switch Pt 00:01.800` が残る。図23は11の第4小節と13の第4・5小節を同時に表示する。本文と3図のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致。原版のドラッグ後のSGP実物は取得できず、保存値は調査本文を参照した。[原版の調査記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#リンク解除の直後と解除後の独立編集) · [図21](../../legacy/windows/docs/analysis/original-gui/figures/patcc-21-mixed-selection.jpg) · [図22](../../legacy/windows/docs/analysis/original-gui/figures/patcc-22-marker-drag.jpg) · [図23](../../legacy/windows/docs/analysis/original-gui/figures/patcc-23-both-marker-rows.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-37/reference.sha256)

D。UIF-06-36で編集した1280 pt版を両幅の入力にした。11にはGrid index 12・マスク3・Flags 1／6、13にはそれに加えてGrid index 16・マスク1・Flags 5／6がある。11／13は別GUIDで、27ノートずつ、231／232曲線を持つ。13の表示マスクは1。[入力の来歴](ui-fidelity-uif-06-36-2026-11-15.md)

## macOS Release版での照合

L。旧版のSelect Allは無効で、Ctrl+Aを押したあとのF11は第5小節1点の条件を表示した。Select Allを現在のマーカー行に接続し、Segment内で表示対象の各マーカーを、所属Variationを含めて選べるようにした。Propertiesは共通値を黒、混在を灰色のチェックで示す。混在する項目はアクセシビリティの説明に `Mixed` を付けた。項目の操作は選択中の各マーカーの該当する値に反映する。[旧版のF11](../../local/evidence/ui-fidelity/UIF-06-37/baseline-properties.jpg) · [選択処理](../../apps/desktop/src/editors/Timeline.cpp#L1565) · [Marker(s)の集計](../../apps/desktop/src/editors/ProducerProperties.cpp#L1373)

L。1280 ptのCtrl+A、900 ptのCommand+Aと右クリックメニューで13の第4・5小節を選び、選択色と `Switch Pt 00:01.800` を確認した。F11ではEnter、Exit、Exit側のChord Change、Variation 1が黒いチェック、Enter側のChord ChangeとVariation 2が灰色のチェック。3〜32は空欄だった。別プロセスで同じ2点を選び、両幅でこの状態を再確認した。[1280 ptの混在](../../local/evidence/ui-fidelity/UIF-06-37/wide-mixed-properties.jpg) · [900 ptのSelect All](../../local/evidence/ui-fidelity/UIF-06-37/narrow-menu.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-37/narrow-reopened-properties.jpg)

L・D。1280 ptの対照試行でEnter側のChord ChangeをクリックするとVariation 2の混在が残り、続けてVariation 2をクリックすると共通チェックになった。13の第4小節のEnterがFlags 5になり、第5小節はFlags 5／6のままマスク3になった。11の値を含む他のデータは保持された。2回のUndo後に保存したSGPは入力と全バイト一致した。[一括編集の保存](../../local/evidence/ui-fidelity/UIF-06-37/wide-batch-edit.sgp) · [Undoの保存](../../local/evidence/ui-fidelity/UIF-06-37/wide-undo-batch.sgp)

L・D。両幅で第5小節を単独選択し、39 pt右へドラッグした。選択し直したときにステータスが `Switch Pt 00:02.400` に変わり、解放後も第5小節先頭の3,072 tickに残った。F11には第5小節のEnter・Exitと両方のChord Change、Variation 1だけが出た。11は第4小節、13は第4・5小節のままで、保存したプロジェクト22ファイルは両幅とも入力と全バイト一致した。900 ptで別起動後に縦位置375 ptで撮影すると下段のマーカーの赤い部分が下端で隠れるため、同時表示の下段はドラッグ後の縦位置475 ptの画面とも照合した。[ドラッグ後の1280 pt](../../local/evidence/ui-fidelity/UIF-06-37/wide-dragged.jpg) · [900 ptの両レーン](../../local/evidence/ui-fidelity/UIF-06-37/narrow-both-rows.jpg) · [1280 ptの別起動の両レーン](../../local/evidence/ui-fidelity/UIF-06-37/wide-reopened-both-rows.jpg) · [独立した検証](../../local/evidence/ui-fidelity/UIF-06-37/verification.json)

L。別起動で48 kHzのCore Audio callbackを待機中に確認した。両幅の0〜4,608 tickの範囲WAVは入力と一致し、Release CTestは145件成功した。[範囲WAV](../../local/evidence/ui-fidelity/UIF-06-37/wide.wav) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-37/ctest-final.log)

## 受入と残項目

図21〜23の複数選択、混在、ドラッグ後の時刻とフラグ、両レーン、保存と別起動を受入。Mac版は第5小節の単独選択に合わせてステータスとPropertiesを更新する。原版のドラッグ中のポインターと保存実物、実音は未照合。次は図24・25のVariation 1の再操作による一時非表示と復帰を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
