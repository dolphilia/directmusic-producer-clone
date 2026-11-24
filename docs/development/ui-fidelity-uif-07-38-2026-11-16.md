# UIF-07-38 PChannel 3を宛先6へRemapする

## 原版と比較入力

O。図63を目視した。1280×752 px、96 DPI。第2小節第2拍でPChannel 3を宛先6へRemapすると、その拍から右へ小さい黒の `6` が拍中央に並ぶ。PChannel 2には第2・第4拍の `X` が残り、選択中のMuteトラックは淡黄色。時刻線はx=481、Offsetは `00:00:02.746`。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図63](../../legacy/windows/docs/analysis/original-gui/figures/evt-63-remap-applied.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-38/original-mute-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-38/original.sha256)

L。UIF-07-37で保持したProject2を幅別に複製した。変更前もRemapの開始位置と保存値は正しかった。`6` は拍の左寄りに大きく表示され、Remap区間は青い帯で塗られた。確定後の時刻線は拍頭 `2:2:0`、Offset `00:00:02.500` にあった。[比較入力](ui-fidelity-uif-07-37-2026-11-16.md#保存値と判定) · [変更前の表示](../../local/evidence/ui-fidelity/UIF-07-38/baseline-applied-crop.png) · [変更前の時刻](../../local/evidence/ui-fidelity/UIF-07-38/baseline-applied.txt)

## 確定、描画とTimelineの復帰

I・L。Remapの表示を小さい黒字の拍中央寄せとし、選択トラックの淡黄色の上に描いた。1280 ptでは貼り付け、900 ptではスピンで宛先 `6` を指定し、両幅で `OK` を押した。第2小節第2拍から `6` が始まり、PChannel 2の `X` は2箇所に残った。測定した `6` の濃い画素は原版の4×7 px、Macの約3.5×5.5 pt。枠線、背景の濃淡と字形の差を記録した。[拍中央の描画](../../apps/desktop/src/editors/Timeline.cpp#L3862) · [1280 ptの適用後](../../local/evidence/ui-fidelity/UIF-07-38/wide-props-closed-crop.png) · [900 ptの適用後](../../local/evidence/ui-fidelity/UIF-07-38/narrow-props-closed-crop.png)

L。確定後の時刻線を入力位置 `2:2:379`（4219 clocks）へ戻し、両幅でOffset `00:00:02.746` を確認した。直後のOption＋→／←で4219→4220→4219 clocksと移動できた。Remap済みセルで `Clear Remap` が有効になり、F11のMuteタブはPChannel 3とイベント開始 `2:2:0` を表示した。[確定と時刻の処理](../../apps/desktop/src/editors/Timeline.cpp#L3559) · [確定直後のフォーカスと時刻](../../local/evidence/ui-fidelity/UIF-07-38/narrow-applied.txt) · [Clear Remap](../../local/evidence/ui-fidelity/UIF-07-38/narrow-applied-menu.txt) · [F11](../../local/evidence/ui-fidelity/UIF-07-38/narrow-f11.txt)

## 保存、別起動と判定

L・D。SegmentとProjectを保存し、両幅で別プロセスから開いた。横スクロールで全148拍を照合し、PChannel 3は第2小節第2拍から末尾まで143拍に `6`、前の5拍は空だった。PChannel 2の `X` は2拍、表示中のPChannel 1・4は空。Group 1のPChannel 3の保存値は3840 clocksで宛先6、61440でOriginal。PChannel 2の2区間、PChannel一覧1〜16、他の9トラックとSegment2を保持し、変更前と修正後の `Segment1.sgp` は全バイト一致した。Releaseのコンパイル・リンクとCTest 145件が成功した。[再読込の表示](../../local/evidence/ui-fidelity/UIF-07-38/narrow-reopened-crop.png) · [末尾の表示](../../local/evidence/ui-fidelity/UIF-07-38/narrow-page-5.jpg) · [画面とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-38/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-38/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-38/ctest-release.log)

図63を目視し、MarkerとMute資料は累計17/27。Remapの確定、拍中央の数字と時刻線、入力の復帰、保存と別起動を両幅で受入。次は図64に沿ってMuteの表示をPChannel 2〜5へ1行送る。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-64-mute-scroll-down.jpg)
