# UIF-07-33 PChannel 2の第2小節第2拍だけを解除する

## 原版と比較入力

O。図56を目視した。1280×752 px、96 DPI。図55の全体Muteから同じPChannel 2の第2小節第2拍を左クリックすると、そのセルの `X` が消える。前後の `X`、淡黄色のトラック、x=483の赤い時刻線、Offset `00:00:02.773` が残る。図55・56と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#mute-の拍セルとチャンネル全体) · [図56](../../legacy/windows/docs/analysis/original-gui/figures/evt-56-mute-single-cell.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-33/original-mute-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-33/original.sha256)

L。UIF-07-32の全体Mute済みProject2を幅別に複製した。変更前のReleaseでも同じ拍だけの解除を保存できた。時刻線は拍の先頭 `2:2:0`、Offset `00:00:02.500` に移った。[比較入力](ui-fidelity-uif-07-32-2026-11-16.md#保存値と判定) · [変更前の解除](../../local/evidence/ui-fidelity/UIF-07-33/baseline-click-crop.png) · [変更前の時刻](../../local/evidence/ui-fidelity/UIF-07-33/baseline-click.txt)

## 1拍の解除と時刻線

I・L。同じ拍で押して離したときは、拍の境界でMuteを編集し、時刻線はセル内の入力位置へ戻すようにした。1280／900 ptの両幅で第2小節第2拍の `X` が消え、左右の拍の `X` と淡黄色のトラックを確認した。Offsetは `00:00:02.773`、カーソルは `2:2:420`（4260 clocks）。F11ではMuteタブのPChannel 2とイベントの開始 `2:2:0` を確認した。撮影ポインターとセルが重なるため、黒い `X` の画素確認にはPropertiesを閉じた後の画像を使った。[入力時刻の実装](../../apps/desktop/src/editors/Timeline.cpp#L6254) · [1280 ptの解除後](../../local/evidence/ui-fidelity/UIF-07-33/wide-props-closed-crop.png) · [900 ptの解除後](../../local/evidence/ui-fidelity/UIF-07-33/narrow-props-closed-crop.png) · [F11の表示](../../local/evidence/ui-fidelity/UIF-07-33/narrow-f11.txt)

## 保存、別起動と判定

L・D。SegmentとProjectを保存し、両幅で別プロセスから開いた。第2小節第2拍は空のままで、横スクロールした全148拍のうち残り147拍に `X` があった。表示中のPChannel 1・3・4に `X` はなかった。Group 1のPChannel 2は0 clocksでMute、3840でOriginal、4608で再びMute、61440でOriginal。PChannel一覧1〜16、他の9トラックとSegment2を保持した。変更前と修正後の `Segment1.sgp` は全バイト一致し、`Project2.pro` の差は同ファイルの保存時刻とサイズだった。Releaseのコンパイル・リンクとCTest 145件が成功した。[再読込の表示](../../local/evidence/ui-fidelity/UIF-07-33/narrow-reopened-crop.png) · [全148拍とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-33/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-33/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-33/ctest-release.log)

図56を目視し、MarkerとMute資料は累計12/27。1拍だけの解除、クリック位置の時刻線、保存と別起動を両幅で受入。枠線、PChannel番号の字形と背景の濃淡には図55から引き続き差がある。次は図58の `Clear PChannel 2` で残りの `X` を消す操作を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-58-mute-clear-channel.jpg)
