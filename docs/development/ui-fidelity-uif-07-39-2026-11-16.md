# UIF-07-39 MuteのPChannelを1行送る

## 原版と比較入力

O。図64を目視した。1280×752 px、96 DPI。Mute左端の下矢印を1回押すと、4行の表示がPChannel 1〜4から2〜5へ移る。PChannel 2の第2小節第2・第4拍の `X` は先頭行、PChannel 3の同小節第2拍からの `6` は2行目へ移る。PChannel 4と5には記号がない。上のトラックと時間軸の位置は保たれ、時刻線はx=481、Offsetは `00:00:02.746`。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図64](../../legacy/windows/docs/analysis/original-gui/figures/evt-64-mute-scroll-down.jpg) · [Mute欄の拡大](../../local/evidence/ui-fidelity/UIF-07-39/original-mute-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-39/original.sha256)

L。UIF-07-38でRemapを保存したProject2を幅別に複製した。変更前のReleaseを1280 ptで操作すると、下矢印1回でPChannel 2〜5が表示された。直後はTimelineのフォーカスが外れ、Option＋→で時刻が進まなかった。[比較入力](ui-fidelity-uif-07-38-2026-11-16.md#保存別起動と判定) · [変更前のキー入力後](../../local/evidence/ui-fidelity/UIF-07-39/baseline-cursor-right.txt)

## 1行送りとTimelineのフォーカス

I・L。Mute欄のスクロールバーとその矢印のマウス押下でTimelineにキー入力が届くようにした。1280 ptと900 ptの両方で、下矢印1回でPChannel 2〜5、上矢印1回で1〜4、もう一度下矢印を押して2〜5になることを確認した。第2小節第2・第4拍の `X` と、第2拍からの `6` がPChannel番号と一緒に移った。スクロール前後でMute欄の高さ、上下のトラック位置とTimelineの縦横のスクロール位置を照合した。時刻線は `2:2:379`、Offsetは `00:00:02.746` を保持した。下矢印の直後にOption＋→／←で4219→4220→4219 clocksと移動した。矢印の枠、レールの濃淡と数字の字形に原版との差が残る。[Mute欄の押下処理](../../apps/desktop/src/editors/Timeline.cpp#L2612) · [1280 ptの1行送り](../../local/evidence/ui-fidelity/UIF-07-39/wide-down-crop.png) · [900 ptの1行送り](../../local/evidence/ui-fidelity/UIF-07-39/narrow-down-crop.png) · [900 ptでキーを戻した状態](../../local/evidence/ui-fidelity/UIF-07-39/narrow-cursor-left.txt)

## 保存と別起動

L・D。別プロセスでProject2のSegment1を開き、両幅でPChannel 2〜5と時刻線の復元を確認した。表示先頭のPChannel 2はMacの表示設定に記録され、`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は比較入力とバイト列・更新時刻が一致した。RIFFでGroup 1のPChannel 2のMute区間（3840〜4608、5376〜6144 clocks）、PChannel 3の宛先6（3840 clocks）とOriginalへの復帰（61440 clocks）、PChannel一覧1〜16を照合した。Releaseのコンパイル・リンクとCTest 145件が成功した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-39/wide-reopened-crop.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-39/narrow-reopened-crop.png) · [画像とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-39/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-39/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-39/ctest-release.log)

図64を目視し、MarkerとMute資料は累計18/27。次はPChannel 2〜5を表示したこのProject2と幅別の設定を使い、図65の折りたたみを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-65-mute-collapsed.jpg)
