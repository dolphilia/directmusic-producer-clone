# UIF-07-85 重なる2本目のSineを描いた直後

## 原版と比較条件

O。図04（1280×752 px）では、展開したWetDryMix内で (348,352) から (484,402) へ左ドラッグすると、上昇する青いLinearに重なって下降する赤いSineができる。Sineに黒枠とハンドルが付き、既存Linearの青は左端と交差の右側に見える。停止中の時刻線は押下位置のx=348、Offsetは0.477秒で、`Start, End` は消えている。本文の追加曲線は734〜2065 ticks、78.750→16.250、形状はSine。値領域の下端y=415から両操作点までの63 pxと13 pxを80 px幅で換算すると、両端値と一致する。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図04](../../legacy/windows/docs/analysis/original-gui/figures/paramf-04-second-curve.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#同じストリップに2本描く) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-85/original.sha256)

D・L。UIF-07-82の追試用Projectから独立したコピーを作り、macOS 15.6.1・Retina 2×のReleaseでFile > Open Projectを使用した。SfxAlarmを最大化し、横ズームを5回押した。原版のスナップ設定は記録から確定できなかったため、Macでは座標の換算結果を比較できるよう `Snap To > None` を選んだ。修正前はRetina画像上で (682,697) から (936,798) にドラッグし、赤いSineと青いLinearを確認。縦に81 ptを値域とする換算で新しい曲線の保存値は78.395→16.049だった。[入力の来歴](ui-fidelity-uif-07-82-2026-11-17.md#原版と追試用project) · [入力待ちの照合](ui-fidelity-uif-07-84-2026-11-17.md#修正と再照合) · [修正前の曲線](../../local/evidence/ui-fidelity/UIF-07-85/wide-drawn-detail.png) · [初期Snapの表示](../../local/evidence/ui-fidelity/UIF-07-85/wide-final-snap-before.txt)

## 修正と操作結果

I・L。82 ptの展開行で上下の境界を除いた80 ptをEchoの0〜100に対応させた。マウス位置からの値、描画位置、全体移動の値差で同じ尺度を使う。両幅は下端から63 ptと13 ptの点へ合わせ、Retina画像の (682,698) から (936,798) にドラッグした。確定直後に赤い下降Sine、黒い選択枠とハンドル、青い既存Linearを確認した。時刻線は734 ticks、Offsetは0.477秒。待機表示が消え、Timelineにフォーカスが残り、再クリックなしのOption＋右で735 ticksへ進んだ。Macの横倍率と、図04で曲線の重なりの上を通る点線には差がある。[値の換算と描画](../../apps/desktop/src/editors/Timeline.cpp#L3833) · [全体移動の換算](../../apps/desktop/src/editors/Timeline.cpp#L6690) · [1280 ptの確定直後](../../local/evidence/ui-fidelity/UIF-07-85/wide-final-drawn-detail.png) · [900 ptの確定直後](../../local/evidence/ui-fidelity/UIF-07-85/narrow-drawn-detail.png) · [900 ptのフォーカスと入力](../../local/evidence/ui-fidelity/UIF-07-85/narrow-key-focus.txt)

L。900 ptの別起動後、終了端だけを垂直に4 pt上へ動かすと終了値が16.250から21.250へ移った。曲線全体を4 pt下へ動かした試行では両端が73.750→11.250となった。両操作とも時刻を保持し、各Undo一回で保存済みの2曲線に戻った。[端点のProperties](../../local/evidence/ui-fidelity/UIF-07-85/narrow-endpoint-properties.txt) · [全体移動のProperties](../../local/evidence/ui-fidelity/UIF-07-85/narrow-move-properties.txt) · [Undo後](../../local/evidence/ui-fidelity/UIF-07-85/narrow-move-undo-detail.png)

## 保存・別起動と判定

L・D。両幅でSave ProjectのSfxAlarm.sgp保存を確定し、独立プロセスで開き直した。展開済みのWetDryMixで2本が青く現れ、Sineを再選択できた。両幅のSGPは全バイト一致。既存Linearは401〜1928 ticks、25.000→59.000を保持し、Sineは734〜2066 ticks、78.750→16.250、形状ID 16。開始と端点値は原版記録に一致し、終了時刻はMacの横倍率で2066 ticksに換算され、1 tickの差が残った。SGPの差分は `prcc` に追加された24バイトとチャンク長。PROの差分はSfxAlarmの保存時刻とサイズで、他19ファイルと参照20件を保持した。別起動とUndo後の両幅のファイルを保存直後のハッシュ・更新時刻に照合した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-85/wide-reopen-before-menu-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-85/narrow-reopen-before-menu-detail.png) · [RIFF・参照と画像の検証](../../local/evidence/ui-fidelity/UIF-07-85/verification.json)

L。900 ptの別起動ではCore Audio callbackで48 kHzのWave 70,235フレーム・欠落0件・1.463秒での自然終了を確認した。Echoの自動化は未対応と通知された。修正して受入。追試の4/38図を目視。Release CTest 145件成功。[再生中の通知](../../local/evidence/ui-fidelity/UIF-07-85/narrow-reopen-play.txt) · [Core Audio callback](../../local/evidence/ui-fidelity/UIF-07-85/narrow-reopen-run-monitor.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-85/build-verified.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-85/ctest-release.log)
