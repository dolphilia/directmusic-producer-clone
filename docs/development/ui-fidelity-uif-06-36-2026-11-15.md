# UIF-06-36 リンク解除後の13だけに下降曲線とマーカーを追加

## 原版の図と入力

O。図16〜20を個別に目視した。図16は13の第4小節の赤い下降曲線、図17は第5小節でCtrl+Insを押したときのAdd New Tracks、図18はEnter and Exit (Chord Trigger)を含む6種類のサブメニューを示す。図19では13の第5小節に緑・赤のマーカーが現れ、図20のMarker(s)ではEnter・Exitと両方のChord Change、Variation 1がオン。記録では11は231曲線と第4小節のマーカーのままで、13にだけ下降曲線と第5小節のマーカーが追加された。本文と5図のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致。原版の `unlinked-controls-SSBird.sgp` 実物は指定コミットとローカルの作業資料に見つからず、保存値は本文の比較表を参照した。[原版の調査記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#リンク解除の直後と解除後の独立編集) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-36/reference.sha256)

D。UIF-06-35の解除直後の保存版を複製した。PChannel 11／13の `ppfd` は0で、両方が27ノート、231曲線、Grid index 12のEnter／Exitを持つ同じPart GUIDを指す。別のPartとPChannel 12も含まれる。11の表示マスクは3／3、13は1。[入力の来歴](ui-fidelity-uif-06-35-2026-11-15.md)

## macOS Release版での照合

L・D。変更前の描画では、第4小節の最初のグリッド後半を次のグリッドからの負のオフセットとして保存していた。また、マーカーの挿入と同時にPropertiesが開いた。開始時刻を含むグリッドを新規曲線の保存基準にし、読み込んだ曲線のグリッドとオフセットはその組で時刻が一致する間は保持するようにした。マーカー挿入の直後はTimelineに留まり、F11でPropertiesを開く。[変更前の保存](../../local/evidence/ui-fidelity/UIF-06-36/baseline/SSBird.sgp) · [曲線の保存処理](../../modules/formats/src/style.cpp#L201) · [マーカーの挿入処理](../../apps/desktop/src/editors/Timeline.cpp#L1541)

L。1280／900 ptで、13のMod Wheel行を選び、Option+Returnで描画待機にして第4小節をドラッグした。淡黄色の行、赤い下降Sineと黒いハンドル、`Curve 00:01.904` を確認。11の第3小節のSineは残り、第4小節に下降曲線は現れなかった。F11でSineと114→19を確認した。時刻欄は開始を `4:1:2:-58` と表示し、保存上のグリッド12とオフセット134と同じ2,438 tickを指す。[1280 ptの描画](../../local/evidence/ui-fidelity/UIF-06-36/wide-drawn.jpg) · [900 ptの描画](../../local/evidence/ui-fidelity/UIF-06-36/narrow-drawn.jpg) · [曲線のProperties](../../local/evidence/ui-fidelity/UIF-06-36/narrow-curve-properties.jpg)

L。13の第5小節を選び、Mac版のAdd Track(s)ショートカットであるShift+Command+Tでダイアログを開いた。両幅でEscで戻り、SGPは曲線確定直後の保存と一致した。原版のサブメニューと同じ6項目とCtrl+Ins表記を目視し、右クリックからEnter and Exit (Chord Trigger)を実行した。13の第5小節先頭の緑・赤と `Switch Pt 00:02.400` を確認した。F11でEnter、Exitと双方のChord Change、Variation 1だけがオンだった。Computer UseのmacOS入力はInsertに対応しておらず、ダイアログへの遷移はMac版のショートカットで照合した。[Add New Tracks](../../local/evidence/ui-fidelity/UIF-06-36/wide-add-tracks.jpg) · [サブメニュー](../../local/evidence/ui-fidelity/UIF-06-36/wide-six-types.jpg) · [挿入直後](../../local/evidence/ui-fidelity/UIF-06-36/wide-inserted.jpg) · [F11](../../local/evidence/ui-fidelity/UIF-06-36/wide-marker-properties.jpg)

D・L。13の新しいPartにはGrid index 12、オフセット134、長さ537 tick、114→19、CC1、Sine、Variationマスク1の曲線が32バイト1件増えた。Grid index 16のマーカーはマスク1、Flags 5／6。第4小節のマーカー2レコードと27ノートは両方に保持し、11のPartと12のPartは全バイト一致した。3参照の `ppfd` は0。13のGUIDだけが新しくなり、両幅の最終SGP間の差は、そのGUIDの2箇所だった。Undoではマーカー追加前、次に解除直後の保存に全バイト一致し、Redoで最終版に戻った。別プロセスで下降曲線と第5小節、Propertiesの値を復元した。プロジェクトの他21ファイルは入力と一致。[保存後のSGP](../../local/evidence/ui-fidelity/UIF-06-36/wide/SSBird.sgp) · [再起動した900 pt](../../local/evidence/ui-fidelity/UIF-06-36/narrow-reopened.jpg) · [再起動後のProperties](../../local/evidence/ui-fidelity/UIF-06-36/narrow-reopened-marker-properties.jpg) · [独立した検証](../../local/evidence/ui-fidelity/UIF-06-36/verification.json)

L。48 kHzのCore Audio callbackを別起動後の待機中に確認した。0〜4,608 tickの範囲WAVは両幅とも入力と全バイト一致した。既存のPattern Trackテストに第4小節の下降曲線の保存値とPartRefの分離を加え、Release CTestは145件成功した。[範囲WAV](../../local/evidence/ui-fidelity/UIF-06-36/wide.wav) · [既存試験の拡張](../../tests/segment_ref_tests.cpp#L720) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-36/ctest-release.log)

## 受入と残項目

図16〜20の下降曲線、ダイアログの取消し、右クリックによるマーカー挿入、F11、独立した保存、Undo／Redoと別起動を受入。原版の保存実物、Ctrl+Insの実機入力、Variation別のMIDI収録比較、実音は未照合。次は図21〜23のマーカー複数選択と混在値、ドラッグ後の時刻を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
