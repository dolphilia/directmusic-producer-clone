# UIF-06-46 SSBirdの6小節と17小節のPattern反復

## 原版と入力

O。再生順資料の図09・10を個別に目視した。09ではSegment Propertiesが17 Bars、第9小節からピアノロールとCC行に斜線が入り、音符・曲線・マーカーが8小節の間隔で反復する。10では第9小節で13の2が赤い。原版本文は、第1・第2周期と第17小節で赤い2、チャンネル13のNote On 6件＋6件＋1件を記録している。本文と2図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。原版の17小節版SGPと収録MIDI実物は手元と調査2コミットで未取得。[図09](../../legacy/windows/docs/analysis/original-gui/figures/varplay-09-segment-17-bars.jpg) · [図10](../../legacy/windows/docs/analysis/original-gui/figures/varplay-10-reset-on-second-cycle.jpg) · [原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#variation-ボタンと再生順の設定) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-46/reference.sha256)

D。比較用入力はUIF-06-42で保存した6小節のSSBird。13は両方を表示し、`in order from first`。各幅にResetオフの編集用と、Resetオンの別起動用を用意した。100 BPM・1/4、PatternとPartは8小節。[入力の来歴](ui-fidelity-uif-06-42-2026-11-15.md)

## 実装とGUI・MIDI照合

L。1280／900 ptでオフ初回、同じプロセスのオフ2回目、Patternタブでオンへ切替後、オン保存版の別起動初回を収録した。両幅の8試行は第4小節の前後で13の2が赤く、3.600秒で自然終了した。8本のSMFはUIF-06-39の単独2収録と全バイト一致し、チャンネル13は各6音。UIF-06-43で保留した6小節の開始・Reset切替・別起動の差を再照合した。[1280 ptのオフ2回目](../../local/evidence/ui-fidelity/UIF-06-46/wide-6-off-repeat-first.jpg) · [900 ptのオン切替後](../../local/evidence/ui-fidelity/UIF-06-46/narrow-6-on-after-toggle-first.jpg) · [オン保存版の別起動](../../local/evidence/ui-fidelity/UIF-06-46/wide-6-on-cold-first-pt.jpg)

D・I。Segment上のPatternの反復を描画に加えた。Patternの周期ごとにPartの起点を置き、Partが短い場合はその周期内に置ける反復も計算する。見えている範囲に交わる音符・曲線・Var Switch Pointを描画し、反復範囲に斜線を重ねる。反復の位置は保存済みの音符や曲線をもとに画面に描く。今回照合したのはPatternとPartがともに8小節のケース。反復位置での編集の原版挙動と、PatternとPartの長さが異なる場合の原版表示は未照合。[反復の範囲計算](../../apps/desktop/src/editors/PatternRepeats.h#L9) · [ピアノロールの描画](../../apps/desktop/src/editors/PatternRoll.cpp#L287) · [マーカーとCCの描画](../../apps/desktop/src/editors/Timeline.cpp#L4448)

L。両幅でProject Treeの子項目SSBirdからSegment Properties > Lengthを開き、Measuresを6から17に置き換えて確定した。第9小節以降の斜線、両Variationの音符と紫の重なり、Mod Wheelの上昇・下降、第12・13小節に反復するマーカーを確認した。900 ptでは横スクロールして第17小節まで表示し、再生中も第17小節へ追従した。17小節版をSave Projectで保存して別プロセスで開き、17 Bars、Patternの8小節・1/4・Resetオンと表示の反復を確認した。[Lengthの確定後](../../local/evidence/ui-fidelity/UIF-06-46/wide-17-properties.jpg) · [1280 ptの反復](../../local/evidence/ui-fidelity/UIF-06-46/wide-17-arrangement-pt.jpg) · [900 ptの横スクロール後](../../local/evidence/ui-fidelity/UIF-06-46/narrow-17-scrolled-pt.jpg) · [再読込したPattern設定](../../local/evidence/ui-fidelity/UIF-06-46/narrow-17-reopen-pattern.txt)

L・D。17小節の第1・第2周期と第17小節の採取点すべてで13の2が赤かった。5本の収録は全バイト一致。Note Onは最初の6音、それらを6,144 tickずらした6音、12,672 tickの最初の1音で、10.200秒・13,056 tickで自然終了した。各モニターで48 kHzのCore Audio callback、DLS発音フレーム、収録ドロップ0を確認。音響録音・聴取と物理MIDIは今回未実施。[第2周期](../../local/evidence/ui-fidelity/UIF-06-46/wide-17-final-second-pt.jpg) · [再読込した900 ptの第17小節](../../local/evidence/ui-fidelity/UIF-06-46/narrow-17-replay-third-pt.jpg) · [収録SMF](../../local/evidence/ui-fidelity/UIF-06-46/wide-17-final.mid) · [画像・イベント・モニターの照合](../../local/evidence/ui-fidelity/UIF-06-46/verification.json)

D。17小節のSGPは両幅で全バイト一致し、6小節のResetオン版との差は `segh` のLength 4,608→13,056 tickだけだった。Pattern、Part、音符、曲線、マーカーとその他20文書は一致した。PROではSSBirdのファイル時刻だけが更新された。別起動に使った6小節の各22ファイルは全バイト一致。6プロセスは終了コード0、Release CTest 145件成功。[保存SGP](../../local/evidence/ui-fidelity/UIF-06-46/wide/SSBird.sgp) · [保存の独立照合](../../local/evidence/ui-fidelity/UIF-06-46/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-06-46/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-46/ctest-release.log)

## 判定

6小節の再試験と17小節での描画・保存・再演奏を受入。再生順資料は累計10／29点。UIF-06-43の6小節の保留は、この条件で解消した。次は第4小節のEnterとExitをVariationごとに分けた保存状態を、図11〜15に沿って照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
