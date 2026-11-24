# UIF-07-32 PChannel 2全体をMuteにする

## 原版と比較入力

O。図55を目視した。1280×752 px、96 DPI。第2小節第2拍の右クリック位置に時刻線を残し、Offsetは `00:00:02.773`。選択したMuteトラックの拍セルは淡黄色で、PChannel 2にだけ拍の中央に黒い `X` が並ぶ。第1小節から始まり、第4小節の6/8で列間隔が半分になる。最初の `X` の黒い領域は9×9 px。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#mute-の拍セルとチャンネル全体) · [図55](../../legacy/windows/docs/analysis/original-gui/figures/evt-55-mute-entire-channel.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-32/original-mute-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-32/original.sha256)

L。UIF-07-31の空セルを含むProject2を幅別に複製した。変更前のReleaseでPChannel 2全体のMuteを保存できた。`X` は各拍の左端に寄り、消音された行は青みのある灰色だった。時刻線は第2拍の先頭、Offset `00:00:02.500` に移った。[比較入力](ui-fidelity-uif-07-31-2026-11-16.md#保存値と判定) · [変更前の表示](../../local/evidence/ui-fidelity/UIF-07-32/baseline-muted-crop.png) · [変更前の時刻](../../local/evidence/ui-fidelity/UIF-07-32/baseline-muted.txt)

## 描画、時刻線と再読込

I・L。選択したMuteトラックの拍セルに淡黄色のグラデーションを適用し、消音した拍の中央に黒い `X` を2本の線で描いた。先頭の `X` の黒い領域は両幅で約8.5×9 pt。全チャンネル操作後のカーソルは拍内のクリック位置へ戻し、両幅でOffset `00:00:02.773`（4260 clocks）を確認した。[描画の実装](../../apps/desktop/src/editors/Timeline.cpp#L3672) · [全チャンネル操作](../../apps/desktop/src/editors/Timeline.cpp#L3477) · [1280 pt](../../local/evidence/ui-fidelity/UIF-07-32/wide-muted-crop.png) · [900 pt](../../local/evidence/ui-fidelity/UIF-07-32/narrow-muted-crop.png)

L。SegmentとProjectを保存し、1280／900 ptの両幅で別プロセスから開いた。横スクロールで重なりのある範囲を採取し、4/4から6/8に変わる61440 clocksの全148拍に `X` があることを照合した。表示されたPChannel 1・3・4に `X` はなかった。再読込直後のMuteトラックは未選択の灰色で、時刻線は4260 clocksを保持した。[1280 ptの再読込](../../local/evidence/ui-fidelity/UIF-07-32/wide-reopened-crop.png) · [900 ptの末尾の画面](../../local/evidence/ui-fidelity/UIF-07-32/narrow-page-5.jpg) · [全148拍の照合](../../local/evidence/ui-fidelity/UIF-07-32/verification.json)

## 保存値と判定

L・D。Group 1のMuteトラックにPChannel 2の `Mute` を0 clocks、`Original` を61440 clocksに1件ずつ保存した。PChannel一覧は1〜16。変更前と修正後の `Segment1.sgp` は全バイト一致し、他の9トラックと `Segment2.sgp` を保持した。`Project2.pro` の差はSegment1の保存時刻とファイルサイズだった。Releaseのコンパイル・リンクとCTest 145件が成功した。[RIFFと保存の照合](../../local/evidence/ui-fidelity/UIF-07-32/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-32/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-32/ctest-release.log)

図55を目視し、MarkerとMute資料は累計11/27。PChannel 2の全体Mute、両幅での拍中央の `X` と時刻線、保存・別起動を受入。枠線、PChannel番号の字形と背景の濃淡には差が残る。次は図56のとおり、同じPChannelの第2小節第2拍だけを左クリックで解除する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-56-mute-single-cell.jpg)
