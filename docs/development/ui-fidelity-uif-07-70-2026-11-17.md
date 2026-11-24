# UIF-07-70 TypeをLinearに変更した直後の曲線

## 原版と比較入力

O。図51（1280×752 px）を目視した。Type一覧を閉じると `Echo1-WetDryMix Properties` のTypeが青く選択された `Linear` になり、Timelineの赤い上辺が直線になる。選択枠とハンドルは残る。原版の記録ではSineから変えても時刻 `1:1:3:17 → 1:3:2:-45`、値 `26.250 → 75.000` を保持した。この切替直後の原版ファイルのバイトは未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図51](../../legacy/windows/docs/analysis/original-gui/figures/param-51-linear.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#形状反転端点と移動) · [原版の曲線部分](../../local/evidence/ui-fidelity/UIF-07-70/original-curve.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-70/original.sha256)

D・L。UIF-07-69でSineを保持した幅別Projectをそれぞれ複製した。macOS 15.6.1、Retina 2×、個別設定のReleaseでFile > Open Projectから開き、SfxAlarmを最大化してWetDryMixを展開、横ズームを5回押して曲線を選んだ。Macの比較入力は原版とは別の描画で、時刻 `1:1:3:25 → 1:3:2:-40`、Duration `0:1:3:-65`、表示値 `27.160 → 75.309`。[比較入力の来歴](ui-fidelity-uif-07-69-2026-11-17.md#保存値と判定) · [変更前のSine](../../local/evidence/ui-fidelity/UIF-07-70/wide-selected-timeline-detail.png)

## 確定直後の描画とフォーカス

I・L。1280 ptで一覧からLinearをクリックし、900 ptではF4・下矢印・Returnで確定した。両幅で一覧が閉じ、TypeのLinearにフォーカスが戻り、Start Time、End Time、Duration、両端の値と赤い選択枠、黒いハンドルを保持した。赤の上辺をRetina画像の9列で読み、両端の採取点を結ぶ線との差の最大はSineで8.20 px、Linearで0.62 px、別起動のLinearも0.62 pxだった。Macのフォーカスは欄の文字領域全体を強調し、選択時の時刻線は曲線開始にある。原版図では文字付近だけが青く、時刻線は曲線の内側にある。[1280 ptの確定直後](../../local/evidence/ui-fidelity/UIF-07-70/wide-linear.jpg) · [900 ptの確定直後](../../local/evidence/ui-fidelity/UIF-07-70/narrow-linear.jpg) · [Linearの上辺と選択枠](../../local/evidence/ui-fidelity/UIF-07-70/narrow-linear-timeline-detail.png) · [描画とRIFFの検証](../../local/evidence/ui-fidelity/UIF-07-70/verification.json)

## 保存・別起動と判定

L・D。両幅でFile > Save Projectを実行して終了し、別プロセスで開き直すと、TypeのLinearと直線の赤い上辺を復元した。入力と保存後の `SfxAlarm.sgp` を比べ、差は `prcc` の形状ID `16 → 2` の1バイトだった。曲線1件の409〜1688 ticks、27.16049〜75.30865、Group 1、Wave、埋め込みAudioPathは一致した。PROではSfxAlarmの更新時刻を更新し、参照20件と他19ファイルの内容・更新時刻を保持した。幅別の保存後SGPはバイト一致した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-70/wide-reopen-linear-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-70/narrow-reopen-linear-detail.png) · [RIFFと参照の検証](../../local/evidence/ui-fidelity/UIF-07-70/verification.json)

L。両方の別起動でPlay From Startを実行し、48 kHzのCore Audio callbackでWaveを70,235フレーム生成して約1.463秒で自然終了した。Echo1に対するParameter Controlは現行の再生で未対応と通知される。Echoの音響変化と実音の録音は未照合。[1280 ptのcallback](../../local/evidence/ui-fidelity/UIF-07-70/wide-reopen-monitor.json) · [900 ptのcallback](../../local/evidence/ui-fidelity/UIF-07-70/narrow-reopen-monitor.json) · [再生中の通知](../../local/evidence/ui-fidelity/UIF-07-70/narrow-reopen-play.txt)

現行実装で受入。Parameter Control資料の22/33図を目視した。Release構成済みツリーから確認した現行ビルドでCTest 145件に成功。次は図52のFlip Horizontalを照合する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-70/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-70/ctest-release.log)

UIF-07-71の開始時に1280 ptの保存済みコピーを誤って開き、SGP・PROと一部の画面証拠を上書きした。SGPとPROは作業開始前の複製から内容と更新時刻を復元した。同じ実行コードとUIF-07-69のSineの複製で操作前と保存時の画面を再採取し、`wide-recaptured-` を付けて記録した。確定直後、別起動、再生の証拠と検証結果は当初の記録。再採取を使った検証結果も一致した。[再採取したSineのProperties](../../local/evidence/ui-fidelity/UIF-07-70/wide-recaptured-properties.jpg) · [再採取したSineのTimeline](../../local/evidence/ui-fidelity/UIF-07-70/wide-recaptured-selected-timeline.jpg) · [検証コード](../../local/evidence/ui-fidelity/UIF-07-70/verify.py)
