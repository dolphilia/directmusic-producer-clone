# UIF-06-38 解除後のVariation 1を再操作して曲線を表示し直す

## 原版の図と入力

O。図24・25を個別に目視した。13でVariation 1をダブルクリックすると、第3小節の上昇と第4小節の下降が隠れ、後半の既存CCと第4小節のマーカーが見える。再度ダブルクリックすると、追加曲線2本と第5小節のマーカーが戻る。11の上昇は両方の画面にあり、Offsetは `00:00:00.153`。本文と比較に使った図12・24・25のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の調査記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#再生時の-variation-と-midi) · [図24](../../legacy/windows/docs/analysis/original-gui/figures/patcc-24-same-variation-hidden.jpg) · [図25](../../legacy/windows/docs/analysis/original-gui/figures/patcc-25-same-variation-restored.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-38/reference.sha256)

I。図24とVariation 2を表示した図12では、13のピアノロール、Mono AT、Mod Wheelの比較領域で青い画素の位置が一致した。この画面から、非表示中はVariation 2相当と判断した。原版の途中状態の保存マスクは未採取。同梱Helpにはダブルクリックで単独表示し、同じ操作で前の表示に戻すとある。前の表示を復元できない場合の選択順は原版資料から確定できていない。[図12](../../legacy/windows/docs/analysis/original-gui/figures/patcc-12-linked-variation2.jpg) · [同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/workingwithmultiplevariations.htm) · [画像の照合結果](../../local/evidence/ui-fidelity/UIF-06-38/verification.json)

D。UIF-06-37の保存版を複製した。11の表示マスクは3／3、13は1。11・13は別GUIDで27ノートずつ、曲線は231／232件。第4小節は両方にあり、第5小節のマーカーは13だけにある。[入力の来歴](ui-fidelity-uif-06-37-2026-11-15.md)

## macOS Release版での照合

L。旧版で保存済みのVariation 1を開くと、同じボタンのダブルクリック後も1の表示が続いた。前の表示を覚えている場合はそのマスクに戻す。別のマスクを復元できない場合は、ノート・曲線・マーカーのある有効なVariationを番号順で探し、末尾では先頭へ戻る方式にした。この入力ではVariation 2を選ぶ。1280 ptで直前に1・2を選んでいた試行では、1の単独表示からダブルクリックで両方に戻ることも確認した。[旧版](../../local/evidence/ui-fidelity/UIF-06-38/baseline-repeated.jpg) · [表示切替の実装](../../apps/desktop/src/editors/Timeline.cpp#L1125) · [直前の複数選択への復帰](../../local/evidence/ui-fidelity/UIF-06-38/wide-prior-restored.jpg)

L。1280／900 ptで13のVariation 1を2回ダブルクリックした。1回目は第3・4小節の追加曲線と第5小節のマーカーが隠れ、後半のMono ATとMod Wheel、第4小節のマーカーが見えた。2回目は追加曲線2本と第5小節のマーカーが戻った。11の上昇、`1:1:197`、Offset `00:00:00.153` を保持し、フォーカスは13のVariation 1ボタンに残った。黒鍵と白鍵の配置を見比べるための別画像では、13の鍵盤スクロールを22から26に調整した。[1280 ptの非表示](../../local/evidence/ui-fidelity/UIF-06-38/wide-hidden.jpg) · [1280 ptの復帰](../../local/evidence/ui-fidelity/UIF-06-38/wide-restored.jpg) · [900 ptの非表示](../../local/evidence/ui-fidelity/UIF-06-38/narrow-hidden.jpg) · [900 ptの復帰](../../local/evidence/ui-fidelity/UIF-06-38/narrow-restored.jpg) · [鍵盤位置を調整した比較](../../local/evidence/ui-fidelity/UIF-06-38/wide-hidden-pitch-aligned.jpg)

D・L。両幅の非表示保存版では13の `pprc` が1→2となり、SGPの差はその1バイトだけだった。復帰版は入力のSGPと全バイト一致し、他21ファイルも保持された。1280 ptでは非表示操作、900 ptでは復帰操作を1回のUndo／Redoで切り替え、保存値を照合した。別起動で非表示版を両幅で確認し、F11で第4小節のVariation 2とExit側だけのChord Changeを読んだ。復帰版の別起動では第5小節が再び見え、F11でVariation 1と両方のChord Changeを確認した。[非表示版の別起動](../../local/evidence/ui-fidelity/UIF-06-38/narrow-reopened-hidden.jpg) · [非表示版のMarker(s)](../../local/evidence/ui-fidelity/UIF-06-38/narrow-reopened-marker.jpg) · [復帰版の別起動](../../local/evidence/ui-fidelity/UIF-06-38/narrow-reopened-restored.jpg) · [復帰版のMarker(s)](../../local/evidence/ui-fidelity/UIF-06-38/wide-restored-marker.jpg) · [保存と画像の照合](../../local/evidence/ui-fidelity/UIF-06-38/verification.json)

L。別起動の待機中に48 kHzのCore Audio callbackを確認した。4保存版の0〜4,608 tickの範囲WAVは前回と全バイト一致した。Release CTestは145件成功した。[範囲WAV](../../local/evidence/ui-fidelity/UIF-06-38/wide-hidden.wav) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-38/ctest-release.log)

## 受入と残項目

図24・25の一時非表示と復帰、11の表示と時刻の保持、保存、Undo／Redo、別起動を受入。途中のマスク2は画面から推定してmacOS版で照合した値で、原版の中間保存値と選択規則は未確定。次は図26・27のVariation別の演奏表示とMIDIを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
