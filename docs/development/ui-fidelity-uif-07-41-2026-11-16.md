# UIF-07-41 Mute欄の再展開

## 原版と比較入力

O。図66を目視した。1280×752 px、96 DPI。Mute欄の右端ボタンで再展開すると、約50 pxの4行と左端の専用スクロールが戻る。表示はPChannel 2〜5。第2小節第2・第4拍の `X` は先頭行、同小節第2拍からの `6` は2行目で、PChannel 4と5の拍セルは空。上のBands行と時刻線の横位置は保たれ、下のLyric・Markerは再展開分だけ下がる。時刻線はx=481、Offsetは `00:00:02.746`。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図66](../../legacy/windows/docs/analysis/original-gui/figures/evt-66-mute-expanded.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-41/original-expanded-crop.png)

## 表示と操作

L。UIF-07-40のProject2と折りたたみ状態を保存した設定を幅別に複製した。Segment1を開いて22 ptの要約行を確認し、Optionクリックで時刻 `2:2:379` のMute欄を選択してから右端ボタンを押した。1280 ptと900 ptの両幅で50 ptの4行とPChannel 2〜5、専用スクロールの上下矢印と位置を確認した。Bandsまでの配置は同じで、LyricとMarkerは28 pt下へ戻った。Timelineの縦横のスクロール位置は0、Offsetは `00:00:02.746` を保持した。直後のOption＋左右で4219→4220→4219 clocksと移動した。[比較入力](ui-fidelity-uif-07-40-2026-11-16.md#保存と別起動) · [1280 ptの再展開](../../local/evidence/ui-fidelity/UIF-07-41/wide-expanded-crop.png) · [900 ptの再展開](../../local/evidence/ui-fidelity/UIF-07-41/narrow-expanded-crop.png) · [900 ptのOption＋右](../../local/evidence/ui-fidelity/UIF-07-41/narrow-right.txt)

L。画像で1280 ptの39拍と900 ptの18拍を照合した。4/4から6/8への切替を含み、PChannel 2の `X` は第2小節第2・第4拍だけにあり、PChannel 3は第2拍から `6` が続いた。PChannel 4・5は空。右端のボタンと左のレールの枠、字形、選択したMuteセル始点の青い線には原版との外観差が残る。再展開とフォーカスは前回のReleaseで受け入れた。[画面の照合](../../local/evidence/ui-fidelity/UIF-07-41/verification.json)

## 保存と別起動

L・D。別プロセスでSegment1を開き、両幅で4行、PChannel 2〜5、同じ位置の `X`・`6` と時刻線が復元された。`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は比較入力とバイト列・更新時刻が一致した。Group 1のMute区間2件、PChannel 3から6へのRemapとOriginalへの復帰、PChannel一覧1〜16をRIFFでも照合した。現行Releaseのビルドを確認し、CTest 145件が成功した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-41/wide-reopened-crop.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-41/narrow-reopened-crop.png) · [Releaseビルド確認](../../local/evidence/ui-fidelity/UIF-07-41/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-41/ctest-release.log)

図66を目視し、MarkerとMute資料は累計20/27。次は再展開後のProject2で、図67のRemap済みセルのメニューを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-67-remap-existing-menu.jpg)
