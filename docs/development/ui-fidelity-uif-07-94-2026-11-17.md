# UIF-07-94 WetDryMixからUndoして2曲線を復元

## 原版と比較条件

O。図13（1280×752 px）では、上下反転を保存した後でWetDryMixの空白をクリックし、Ctrl＋Zを1回押すと2曲線が反転前の青い形に戻る。背景は灰色になり、時刻線はクリック位置のx=496でOffset 1.420秒。開いたままの `Audiopath Audiopath Properties` にはAudiopathとInfoのタブがあり、Name欄に `Audiopath` が表示される。調査記録では、保存直後にフレームにフォーカスがあった試行でCtrl＋Zを押しても反転が残った。ストリップからUndoして保存した値はLinearが25.000→59.000、Sineが79.000→16.000だった。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図13](../../legacy/windows/docs/analysis/original-gui/figures/paramf-13-undo.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#重なり全選択と一括反転) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-94/original.sha256)

D・L。UIF-07-87の幅別Projectを独立したコピーにして、macOS 15.6.1・Retina 2×のReleaseで開いた。SfxAlarmを最大化して横ズームを5回押し、図11の上下反転と図12の選択解除を再現してツールバーのSave Fileで保存した。900 ptでは試験用の設定でPropertiesを曲線の下に置いた。1280 ptの修正前Releaseはフレーム側とストリップ側のどちらからでもCtrl＋Zで2曲線を戻した。ストリップ側のUndoで、Propertiesは `SfxAlarm Segment Properties` に切り替わった。[比較入力の来歴](ui-fidelity-uif-07-87-2026-11-17.md#切替と保存の照合) · [修正前のストリップからのUndo](../../local/evidence/ui-fidelity/UIF-07-94/baseline-strip-undo-detail.png) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-07-94/baseline-undo-sheet.txt)

## 修正と再照合

I・L。全曲線の上下反転をUndoしたとき、モデルレスのPropertiesが開いていれば、曲線移動のUndoと同じ処理でSegmentの埋め込みAudiopathを表示するようにした。両幅で保存直後のフレーム側からCtrl＋Zを押すと2曲線が戻り、Ctrl＋Yで保存済みの反転状態に戻った。Mac版で既に使えるフレーム側のUndoは維持した。続いてWetDryMixの空白にフォーカスを置き、Ctrl＋Zを1回押した。両幅で2曲線が反転前の青に戻り、灰色の背景とハンドルのない表示を確認した。時刻線は2181 ticksのままで、Offsetは1.419秒と原版より1 ms短かった。開いたPropertiesは同じ位置でAudiopathとInfoのタブを示し、Nameは `Audiopath` だった。曲線の交差部の点線や窓の外観には差が残る。[Undoの表示処理](../../apps/desktop/src/Main.cpp#L2219) · [フレーム側のUndo](../../local/evidence/ui-fidelity/UIF-07-94/wide-frame-ctrl-z-detail.png) · [ストリップのフォーカス](../../local/evidence/ui-fidelity/UIF-07-94/narrow-strip-focused.txt) · [900 ptのUndo後](../../local/evidence/ui-fidelity/UIF-07-94/narrow-strip-undo-detail.png) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-94/narrow-undo-sheet.jpg)

L・D。最初に保存した `SfxAlarm.sgp` はUIF-07-93の反転後と一致した。Undo後にSave Fileを押す前は反転済みデータがディスクに残り、保存後は反転前の入力とバイト単位で一致した。両幅ともLinearは25.000→59.000、Sineは78.750→16.250に戻った。Mac版は反転前の小数値を復元し、原版のUndo後の値とはSineの両端で各0.250の差がある。Sineの終点は比較入力と同じ2066 ticksで、原版の2065 ticksとは1 tick差。他20ファイルのハッシュと更新時刻およびProject参照20件を保持した。試験の終了確認でProject側の未保存変更を破棄し、保存済みSGPを保持した。修正して受入。追試の13/38図を目視。Release CTest 145件成功。[曲線と保存値の検証](../../local/evidence/ui-fidelity/UIF-07-94/verification.json) · [検証スクリプト](../../local/evidence/ui-fidelity/UIF-07-94/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-94/ctest-release.log)
