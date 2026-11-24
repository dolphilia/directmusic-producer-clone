# UIF-07-86 2本目を描いた直後のF11

## 原版と比較条件

O。図05（391×200 px）では、WetDryMixに2本目のSineを描いてF11を押すと `Parameter Control Track Properties` が開く。最初のタブは `Track Group Assignment` で、続いて `Flags`、`Object`。最初のページには `Track Group:` の値1と、所属先は1グループという2行の説明がある。図はシートの切り出しで、ウィンドウの絶対位置、開閉時のフォーカス、背後の曲線の色は原版の図05からは確認できない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図05](../../legacy/windows/docs/analysis/original-gui/figures/paramf-05-f11-track.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#同じストリップに2本描く) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-86/original.sha256)

D・L。UIF-07-82の追試用Projectを3組に複製し、macOS 15.6.1・Retina 2×のReleaseを独立した設定で起動した。SfxAlarmを最大化して横ズームを5回押し、比較条件として `Snap To > None` を選んだ。UIF-07-85の手順でRetina画像上の (682,698) から (936,798) へドラッグし、赤いSineが確定してからTimelineに再入力せずF11を押した。修正前は `Echo1-WetDryMix Properties` の `Curve(s)` タブが開き、Sineの端点値を表示した。[入力の来歴](ui-fidelity-uif-07-82-2026-11-17.md#原版と追試用project) · [描画操作](ui-fidelity-uif-07-85-2026-11-17.md#修正と操作結果) · [修正前のF11](../../local/evidence/ui-fidelity/UIF-07-86/baseline-f11.jpg) · [修正前のアクセシビリティ出力](../../local/evidence/ui-fidelity/UIF-07-86/baseline-f11.txt)

## 修正と照合

I。Echo曲線を描き終えた時点では、Timelineの選択をその曲線に保ち、Propertiesの対象をParameter Control Trackにした。既存のトラックPropertiesに接続し、タイトル、タブ、入力欄が同じ対象に従う。Timelineで改めて選択・編集すると、その操作の対象がPropertiesに反映される。[描画確定時の選択](../../apps/desktop/src/editors/Timeline.cpp#L7712) · [Propertiesの対象とタブ](../../apps/desktop/src/editors/ProducerProperties.cpp#L5267)

L。1280 pt・900 ptともF11で `Parameter Control Track Properties` が開き、タブはTrack Group Assignment、Flags、Objectの順。最初のページはGroup 1にフォーカスし、原版と同じ2行の説明を表示した。Macでは391×200 ptのモデルレスの窓を本体の右上側に置いた。ネイティブタイトルバー、枠・字形に差がある。赤いSineと青いLinearは窓の背後に見え、Objectタブは両幅でEcho1とPChannels 11を表示した。1280 ptは閉じるボタン、900 ptはF11で閉じた。閉鎖後も赤い選択と734 ticksの時刻線を保持し、Option＋右で735 ticksへ進んだ。1280 ptで再度F11を押すと同じGroup 1のページが開いた。[1280 ptのF11](../../local/evidence/ui-fidelity/UIF-07-86/wide-f11.jpg) · [900 ptのF11](../../local/evidence/ui-fidelity/UIF-07-86/narrow-f11.jpg) · [Group 1へのフォーカス](../../local/evidence/ui-fidelity/UIF-07-86/narrow-f11.txt) · [Echo1とPChannels](../../local/evidence/ui-fidelity/UIF-07-86/narrow-object.jpg) · [閉鎖後のTimeline](../../local/evidence/ui-fidelity/UIF-07-86/narrow-closed-detail.png) · [復帰後のキー入力](../../local/evidence/ui-fidelity/UIF-07-86/narrow-focus.txt)

L・D。両幅でSave Projectを実行し、修正前と修正後の3組のSfxAlarm.sgpは、UIF-07-85の保存物と全バイト一致した。Group 1、PChannel 11、401〜1928 ticks・25.000→59.000のLinear、734〜2066 ticks・78.750→16.250のSine、空のFeedbackを照合した。Sineの終了時刻は原版の記録より1 tick後。Projectの更新はSfxAlarmの保存時刻とファイルサイズで、参照20件と他19ファイルを保持した。修正して受入。追試の5/38図を目視。Release CTest 145件成功。[ファイルと画面の検証](../../local/evidence/ui-fidelity/UIF-07-86/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-86/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-86/ctest-release.log)
