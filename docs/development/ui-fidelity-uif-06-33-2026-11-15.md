# UIF-06-33 リンク中の曲線とVariation別の表示

## 原版の図と試験入力

O。図10〜12を個別に目視した。図10ではL11のCCを開くと第3小節のSineが現れ、上下のVar Switch Pointは第4小節に並ぶ。図11では縦スクロール後にL11とL13のMod Wheel行を同時に見られる。図12ではL13のVariation 2をダブルクリックすると、L13の第3小節の曲線が隠れ、ノートと既存のCCが切り替わる。L11の曲線とL13の第4小節のマーカーは残る。原版記録ではL11の2表示のマスク3／3、L13のマスク1→2、共有Part GUIDと曲線・マーカーの保持を確認している。3図と本文のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#リンク中の-var-switch-point-と表示する-variation) · [図10](../../legacy/windows/docs/analysis/original-gui/figures/patcc-10-l11-cc-mirror.jpg) · [図11](../../legacy/windows/docs/analysis/original-gui/figures/patcc-11-both-curves.jpg) · [図12](../../legacy/windows/docs/analysis/original-gui/figures/patcc-12-linked-variation2.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-33/reference.sha256)

D。UIF-06-32で得た両幅の作業コピーを使用した。L11の2表示のマスクは3／3、L13は1。共有Partには27ノート、元の230曲線と第3小節のSine 1件、第4小節のEnter／Exit 2レコードがある。原版撮影時の凍結入力実物は取得できていない。[入力の来歴](ui-fidelity-uif-06-32-2026-11-15.md)

## macOS Release版の照合

L。変更前の1280 ptで、L11の下側のCC展開、L13のVariation 2への切替、曲線とマーカーの表示が成立した。原版では操作対象のピアノロールの白鍵側が淡黄色だったため、埋め込みのPatternで現在選んでいる表示に反映した。Variationボタンでその表示を選ぶ。既に同じ表示のCCまたはマーカーを選んでいる場合は、その選択を使う。[変更前](../../local/evidence/ui-fidelity/UIF-06-33/wide-baseline-var2.jpg) · [フォーカスの扱い](../../apps/desktop/src/editors/Timeline.cpp#L974) · [ピアノロールの描画](../../apps/desktop/src/editors/PatternRoll.cpp#L189)

L。L11の下側だけでCCを開き、縦位置を1280 ptでは333→475 pt、900 ptでは431→573 ptへ動かした。両方のMod Wheel行を同時に表示し、Variation 1では第3小節のSineが上下に同じ形で出ることを確認した。L13でVariation 2をダブルクリックすると、上のSineの描画は保たれ、下のSineが消え、下段のノートと既存CCが変わり、Mono ATが現れた。第4小節のマーカーを保持し、L13の表示にも残った。別プロセスでVariation 2の表示を復元し、L13のマーカーをF11で確認するとVariation 2とExitのChord Changeがオンだった。Variation 1へ戻すと上下にSineが再表示された。[L11を開いた直後](../../local/evidence/ui-fidelity/UIF-06-33/wide-final-l11-open.jpg) · [1280 ptの両曲線](../../local/evidence/ui-fidelity/UIF-06-33/wide-final-both-var1.jpg) · [1280 ptの切替後](../../local/evidence/ui-fidelity/UIF-06-33/wide-final-var2.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-33/narrow-reopened-var2.jpg) · [マーカーの設定](../../local/evidence/ui-fidelity/UIF-06-33/narrow-var2-marker-properties.jpg) · [Variation 1への復帰](../../local/evidence/ui-fidelity/UIF-06-33/narrow-returned-var1.jpg)

D・L。SGPの保存差はL11下側の `cvau` の1バイトと、Variation 2保存版でのL13の `pprc` の1バイト。L11のマスク3／3とL13の1→2→1を照合し、復帰版は両幅でCC展開直後のSGPと全バイト一致した。231曲線、27ノート、マーカーの2レコード、共有GUID、参照11・12・13、他20ファイルは保持された。PROの差はSSBirdの更新情報。GUI待機中の48 kHz Core Audio callbackを確認し、範囲WAVは4保存版すべてで入力と全バイト一致。Release CTestは145件成功した。[バイトと画面の照合](../../local/evidence/ui-fidelity/UIF-06-33/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-33/ctest-final.log)

## 受入と残項目

図10〜12のCC展開、共有曲線、縦スクロール、Variation 2の表示分離、保存と復帰を受入。淡黄色は既存Sequenceの選択色を使い、Variationによる表示切替では現在のカーソル位置を保持した。Pattern CCの演奏への反映、原版の保存実物、直接の動的操作と実音は未照合。次は図13でリンク中の再生表示とMod WheelのMIDI送出を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
