# UIF-07-76 Undo後の曲線を再選択

## 原版と比較条件

O。図57（391×200 px）は再選択直後の `Echo1-WetDryMix Properties` を示す。表示は `Curve(s)` タブ、Start Time `1:1:3:17`、End Time `1:3:3:8`、Duration `0:2:0:-9`、端点値 `25.000 → 59.000`、Type `Linear`。操作記録では一度Undoした後に曲線をクリックし、赤い塗りとPropertiesが戻った。終了値は移動前の58.750より0.250高い。図57はPropertiesだけの切り出しで、Timelineの時刻線とクリック位置は未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図57](../../legacy/windows/docs/analysis/original-gui/figures/param-57-curve-after-undo.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#形状反転端点と移動) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-76/original.sha256)

D・L。端点変更を保存したUIF-07-73の幅別Projectを個別に複製した。macOS 15.6.1、Retina 2×のReleaseを幅別の独立プロセスで起動し、ファイル選択画面に表示された専用コピーのパスを照合した。SfxAlarmの子窓を最大化し、横ズームを5回押してWetDryMixを展開した。各セッションでPropertiesを開き、曲線の内側を右11 pt・下4 ptへドラッグしてCommand+Zを一度押した。曲線が青に戻り、開いていた `Audiopath Audiopath Properties` のNameに `Audiopath` が表示された。[比較入力の来歴](ui-fidelity-uif-07-73-2026-11-17.md#保存別起動と判定) · [900 ptのファイル選択](../../local/evidence/ui-fidelity/UIF-07-76/narrow-run-file-selection.txt) · [900 ptのUndo](../../local/evidence/ui-fidelity/UIF-07-76/narrow-run-undo-detail.png) · [Undo直後のProperties](../../local/evidence/ui-fidelity/UIF-07-76/narrow-run-undo-properties.jpg)

## 再選択と判定

L。1280 pt・900 ptとも青い塗りの内側を一度クリックした。赤い塗りと黒い選択ハンドルが戻り、Timelineにフォーカスが移った。時刻線はドラッグ開始位置の1300 ticksから、再選択した曲線の開始409 ticksへ移った。Retina画像の行650で赤い範囲はx=621〜911、時刻線のxは620〜621。Propertiesは開いたまま同じ位置で `Echo1-WetDryMix Properties` に替わった。[1280 ptの再選択](../../local/evidence/ui-fidelity/UIF-07-76/wide-run-reselected-detail.png) · [900 ptの再選択](../../local/evidence/ui-fidelity/UIF-07-76/narrow-run-reselected-detail.png) · [1280 ptのTimelineのフォーカス](../../local/evidence/ui-fidelity/UIF-07-76/wide-run-reselected.txt)

L・D。両幅のPropertiesは開始 `1:1:3:25`、終了 `1:3:3:20`、Duration `0:2:0:-5`、`24.691 → 58.025`、`Linear`。開始409、終了1940、長さ1531 ticksで、端点値は各コピーのRIFFにある `24.69135284423828 → 58.02469253540039` を表示桁に丸めた値と一致する。MacのUndoは移動前の値を正確に戻し、原版で観測された0.250の差は照合記録に残す。内容領域は391×172 pt。Macのタイトルバーはネイティブ表示で、下端には原版と同様に `Start From Current` の上部が見える。[1280 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-76/wide-run-reselected-properties.jpg) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-76/narrow-run-reselected-properties.jpg) · [RIFFと位置の検証](../../local/evidence/ui-fidelity/UIF-07-76/verification.json)

L。再選択後も未保存印は消えたままで、保存せず終了した。専用コピー42ファイルと複製元42ファイルのハッシュ・更新時刻、両幅のProject参照20件を照合した。900 ptでは再選択の直前と直後にも専用コピーの21ファイルを照合した。現行実装で受入。Parameter Control資料の28/33図を目視した。Release CTest 145件成功。[900 ptの再選択直前](../../local/evidence/ui-fidelity/UIF-07-76/narrow-before-reselect-files.json) · [900 ptの再選択直後](../../local/evidence/ui-fidelity/UIF-07-76/narrow-after-reselect-files.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-76/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-76/ctest-release.log)
