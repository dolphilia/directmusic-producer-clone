# UIF-07-55 DMOsのStage一覧

## 原版と比較入力

O。図28（396×218 px）を目視した。DMOsのStage一覧は欄の左端と幅にそろって直下に開く。約13 pxの2行が `from the Segment's audiopath`、`from the Performance's active audiopath` の順に並ぶ。Stage欄は白地で、一覧の先頭行に青い選択と白文字があり、下のObject欄に重なる。原版のキー操作や一覧を取り消した直後の状態は図からは確認できない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/param-28-dmo-stages.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-55/original.sha256)

D。UIF-07-54で取消しを確認した配布版Projectを幅別に複製した。SfxAlarmにはGroup 1のWaveと対象未設定のParameter Controlが各1件ある。原版の調査用コピーとの同一性は未確認。[比較入力の来歴](ui-fidelity-uif-07-54-2026-11-17.md#原版と比較入力)

## 一覧の配置と取消し

I・L。修正前の一覧は11 ptの2行で、一覧とStage欄の両方に青い選択があった。Stageの行高を13 ptとし、一覧を開いている間はStage欄を白地にした。青は一覧内の現在行に描き、F4で開いた直後にもStage欄を再描画する。両幅で欄の直下に同じ幅の枠があり、Retina画像でも青い行を26 pxと確認した。タイトルバー、字形、枠と色の細部には差が残る。[修正前](../../local/evidence/ui-fidelity/UIF-07-55/before-popup.jpg) · [Stageの設定](../../apps/desktop/src/editors/AddParameterDialog.h#L60) · [一覧を開くときの再描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L220) · [1280 ptの一覧](../../local/evidence/ui-fidelity/UIF-07-55/wide-popup.jpg)

L。1280 ptでStageの矢印をクリックして開き、一覧外をクリックして閉じた。900 ptではShift＋TabでStageに移り、F4で開いて下キーでPerformance側を青くした。Escで一覧だけを閉じると、両幅ともStageにフォーカスが戻り、Segment側、Echo1、PChannels 11、WetDryMixと有効なOKを確認した。Cancel／Escでダイアログを閉じたあと、Option＋右でTimelineの編集位置が `1:2:0` から `1:2:1` に進んだ。[900 ptのF4直後](../../local/evidence/ui-fidelity/UIF-07-55/narrow-popup.jpg) · [下キーでの移動](../../local/evidence/ui-fidelity/UIF-07-55/narrow-highlight-second.jpg) · [一覧のEsc後](../../local/evidence/ui-fidelity/UIF-07-55/narrow-list-dismissed.txt) · [Timelineのキー入力](../../local/evidence/ui-fidelity/UIF-07-55/narrow-focus.txt)

## 判定

修正して受入。両幅で入力21ファイルの内容と更新時刻を保持し、RIFFにGroup 1のWaveと空の `LIST:prmt` が残ることを確認した。Releaseをビルドし、CTest 145件が成功した。Parameter Control資料の7/33図を照合した。次は図29のPerformance側を確定したときの対象とパラメーターを確認する。[検証結果](../../local/evidence/ui-fidelity/UIF-07-55/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-55/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-55/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
