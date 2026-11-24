# UIF-06-31 リンク中のMod Wheel行に曲線を描く

## 原版の観測と入力

O。図03〜06を個別に目視した。図03ではL13の `CC: 1 Mod Wh` の第3小節を右クリックするとDraw Curveが有効で、右端にInsがある。図04で行は淡黄色になり、ステータス欄に `Start, End` が出る。図05は第3小節の赤い塗りと黒いハンドルを示す。図06の `1 Mod Wheel Curve Properties` はCurve(s)・Reset・Variationsの3タブで、Curve(s)にはStart `3:1:1:63`、End `3:1:4:64`、Duration `0:0:3:1`、Sineと25→106がある。4図と本文のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の内容と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#l13-から-mod-wheel-曲線を追加) · [図03](../../legacy/windows/docs/analysis/original-gui/figures/patcc-03-curve-menu.jpg) · [図04](../../legacy/windows/docs/analysis/original-gui/figures/patcc-04-draw-wait.jpg) · [図05](../../legacy/windows/docs/analysis/original-gui/figures/patcc-05-shared-curve.jpg) · [図06](../../legacy/windows/docs/analysis/original-gui/figures/patcc-06-curve-props.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-31/reference.sha256)

D。UIF-06-30で得た1280／900 ptのL13展開保存版を複製した。両版のSSBirdは全バイト一致し、Variation 1を表示するL13とL11が27ノート・230曲線のPartを共有する。原版撮影時の凍結入力は引き続き取得できていない。[入力の来歴](ui-fidelity-uif-06-30-2026-11-15.md) · [独立したファイル照合](../../local/evidence/ui-fidelity/UIF-06-31/verification.json)

## macOS Release版の照合

L。変更前のL13ではコントローラーを閲覧でき、描画の入口はなかった。1280 ptでは右クリックからDraw Curveを選択し、淡黄色の行、`Start, End`、Offset `00:00:01.331` を確認。Escで待機を解除し、もう一度メニューから描画した。900 ptでは右クリックメニューをEscで閉じた後、行をクリックしてOption+Returnで待機に入った。Mac版のキー表記は既存のSequenceのDraw Curveとそろえた。両幅でドラッグ後に赤い曲線、黒いハンドル、`Curve 00:01.249` を確認した。[変更前](../../local/evidence/ui-fidelity/UIF-06-31/baseline-menu.jpg) · [右クリック](../../local/evidence/ui-fidelity/UIF-06-31/wide-menu.jpg) · [待機](../../local/evidence/ui-fidelity/UIF-06-31/wide-waiting.jpg) · [900 ptのキー操作](../../local/evidence/ui-fidelity/UIF-06-31/narrow-key-waiting.jpg) · [描画後](../../local/evidence/ui-fidelity/UIF-06-31/wide-drawn.jpg)

L。F11でCurve(s)・Reset・Variationsを表示し、Curve(s)の時刻・Duration・種類・始値と終値を図06と照合した。ResetはEnable Resetがオン、Reset Valueは0。Variationsは1がオン。900 ptでは終値をスピンで106→107→106に変更した。浮動窓は391×200 ptとし、両幅の別プロセスから曲線を再選択して同じ値を確認した。[1280 ptの再読込](../../local/evidence/ui-fidelity/UIF-06-31/wide-final-reopened-properties.jpg) · [900 ptの再読込](../../local/evidence/ui-fidelity/UIF-06-31/narrow-final-reopened-properties.jpg) · [Reset](../../local/evidence/ui-fidelity/UIF-06-31/wide-reset.jpg) · [Variations](../../local/evidence/ui-fidelity/UIF-06-31/narrow-final-reopened-variations.jpg)

D・L。共有Partに追加した `DMUS_IO_STYLECURVE` は32バイト1件。Grid index 8、Offset 63、開始1,599 tick、終了2,176 tick、長さ577 tick、Variationマスク1、Sine、CC番号1、25→106。Resetは既存Sequenceと同じ初期化を使い、値0とSegment終端までの2,432 tickを記録した。両幅のSGPは親チャンクの長さ欄とこの1件を除き入力と全バイト一致。元の230曲線と27ノート、空の12、共有PartRef、他20ファイルを保持した。1280 ptのUndoでSGPが入力と全バイト一致し、Redo後は新しい1件が復元した。PROの差はSSBirdの更新情報。[曲線の保存処理](../../modules/formats/src/style.cpp#L900) · [GUIの描画入口](../../apps/desktop/src/editors/Timeline.cpp#L1403) · [Undo](../../local/evidence/ui-fidelity/UIF-06-31/wide-undo.jpg) · [Redo](../../local/evidence/ui-fidelity/UIF-06-31/wide-redo.jpg) · [ファイルの照合](../../local/evidence/ui-fidelity/UIF-06-31/verification.json)

L。48 kHzのCore Audio callbackの待機と、0〜4,608 tickの書き出しを確認した。両保存版の48 kHzステレオWAVは入力と全バイト一致した。現行の内蔵Patternの再生処理にはCC曲線の送出が未接続で、WAVでは既存の音声出力の保持を確認した。Release CTestは145件成功。[Release CTest](../../local/evidence/ui-fidelity/UIF-06-31/ctest-final.log)

## 受入と残項目

図03〜06の描画入口、待機と取消し、曲線の見た目、3タブ、保存・Undo／Redo・別起動を受入。原版で有効なSelect All・Add New CC Track・Delete CC Track・Merge Variationsは今回のPattern CCメニューでは無効。ResetとVariationsのタブ内の原版配置、描画したCCの再生への反映、原版での保存版の読込みと実音は保留。次は図07〜09でVar Switch Pointの種類、挿入とExitのChord Changeを照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
