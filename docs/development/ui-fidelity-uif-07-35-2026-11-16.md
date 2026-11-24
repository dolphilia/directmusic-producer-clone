# UIF-07-35 PChannel 2の第2拍から第4拍へドラッグする

## 原版と比較入力

O。図59を目視した。1280×752 px、96 DPI。第2小節のPChannel 2で第2拍から第4拍へ1回ドラッグすると、第2拍と第4拍に `X` が出て、第3拍は空のままだった。赤い時刻線は始点側のx=480で、Offsetは `00:00:02.733`。終点の `X` には撮影ポインターが重なるため、終点の判定には本文の観測も使った。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#mute-の拍セルとチャンネル全体) · [図59](../../legacy/windows/docs/analysis/original-gui/figures/evt-59-mute-drag-result.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-35/original-mute-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-35/original.sha256)

L。UIF-07-34で全拍を解除したProject2を幅別に複製した。変更前のReleaseで同じ1回のドラッグを実行し、第2拍と第4拍に対応するMute区間を保存できた。時刻線は終点の第4拍先頭 `2:4:0`、Offset `00:00:03.547` に移った。[比較入力](ui-fidelity-uif-07-34-2026-11-16.md#解除保存と別起動) · [変更前のドラッグ](../../local/evidence/ui-fidelity/UIF-07-35/baseline-drag-crop.png) · [変更前の時刻](../../local/evidence/ui-fidelity/UIF-07-35/baseline-drag.txt)

## 始点の時刻線と保存

I・L。拍をまたぐドラッグで、押した時刻を保持するよう修正した。1280／900 ptの両幅で、第2小節第2・第4拍に `X` が付き、第3拍は空だった。時刻線は始点の `2:2:358`（4198 clocks）、Offset `00:00:02.733` を保持した。F11のMuteタブではPChannel 2と第2拍の開始時刻 `2:2:0` を確認した。`X` の画素測定には、ポインターの重なりを避けるためPropertiesを閉じた後の画像を使った。[実装](../../apps/desktop/src/editors/Timeline.cpp#L6254) · [1280 ptの結果](../../local/evidence/ui-fidelity/UIF-07-35/wide-props-closed-crop.png) · [900 ptの結果](../../local/evidence/ui-fidelity/UIF-07-35/narrow-props-closed-crop.png) · [F11の表示](../../local/evidence/ui-fidelity/UIF-07-35/narrow-f11.txt)

L・D。SegmentとProjectを保存し、両幅で別プロセスから開いた。横スクロールして全148拍を照合し、PChannel 2の2拍にだけ `X` があった。表示中のPChannel 1・3・4は空だった。Group 1のPChannel 2に3840と5376 clocksでMute、4608と6144 clocksでOriginalが保存された。変更前と変更後の `Segment1.sgp` は全バイト一致し、PChannel一覧1〜16、他の9トラックとSegment2を保持した。Releaseのコンパイル・リンクとCTest 145件が成功した。[再読込の表示](../../local/evidence/ui-fidelity/UIF-07-35/narrow-reopened-crop.png) · [全148拍とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-35/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-35/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-35/ctest-release.log)

図59を目視し、MarkerとMute資料は累計14/27。1回のドラッグで始点と終点だけをMuteにする操作、始点の時刻線、保存・別起動を両幅で受入。異なる速度や経路のドラッグ、押下中の反映、枠線・番号の字形・背景の濃淡は保留。次は図61のPChannel 3のRemapダイアログを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-61-remap-dialog.jpg)
