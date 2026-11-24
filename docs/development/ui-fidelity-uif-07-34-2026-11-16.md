# UIF-07-34 Clear PChannel 2で全拍のMuteを解除する

## 原版と比較入力

O。図58を目視した。1280×752 px、96 DPI。第2小節第2拍だけを解除した状態から `Clear PChannel 2` を選ぶと、PChannel 2の `X` が画面全体から消える。淡黄色のMuteトラック、PChannel 1〜4の行、クリック位置の時刻線とOffset `00:00:02.773` が残る。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#mute-の拍セルとチャンネル全体) · [図58](../../legacy/windows/docs/analysis/original-gui/figures/evt-58-mute-clear-channel.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-34/original-mute-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-34/original.sha256)

L。UIF-07-33で1拍だけ解除したProject2を幅別に複製し、同じRelease実行ファイルをRetina 2×で開いた。第2小節第2拍の前後に `X` があることを確かめ、その拍を右クリックして `Clear PChannel 2` を選んだ。[比較入力](ui-fidelity-uif-07-33-2026-11-16.md#保存別起動と判定) · [操作前の表示](../../local/evidence/ui-fidelity/UIF-07-34/wide-before-crop.png) · [メニュー](../../local/evidence/ui-fidelity/UIF-07-34/wide-menu.txt)

## 解除、保存と別起動

L。1280／900 ptの両幅で `X` が消え、PChannel 1〜4と淡黄色の拍セルを確認した。時刻線はクリック位置に戻り、Offset `00:00:02.773`、カーソル `2:2:420`（4260 clocks）だった。SegmentとProjectを保存し、両幅で別プロセスから開いた。横スクロールで全148拍を照合し、表示中の4チャンネルに `X` はなかった。折りたたみボタンが重なる箇所は、PChannel 2のセル下側の画素を照合した。再読込でもOffsetを保持した。[1280 ptの解除後](../../local/evidence/ui-fidelity/UIF-07-34/wide-cleared-crop.png) · [900 ptの解除後](../../local/evidence/ui-fidelity/UIF-07-34/narrow-cleared-crop.png) · [再読込の末尾](../../local/evidence/ui-fidelity/UIF-07-34/narrow-page-5.jpg)

L・D。Group 1のMuteトラックからPChannel 2の4イベントが消え、`mute` は12バイトのレコード長を示すヘッダーだけになった。`mutu` のPChannel 1〜16、他の9トラックとSegment2を保持し、両幅の `Segment1.sgp` は全バイト一致した。`Project2.pro` の差はSegment1の保存時刻とサイズだった。検証用実行ファイルはUIF-07-33と一致し、Releaseビルドを確認してCTest 145件が成功した。[全148拍とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-34/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-34/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-34/ctest-release.log)

図58を目視し、MarkerとMute資料は累計13/27。PChannel 2全体のクリア、時刻線、チャンネル一覧と保存・別起動を既存実装で受入。枠線、PChannel番号の字形と背景の濃淡には差が残る。次は図59の、第2拍から第4拍へ1回ドラッグする操作を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-59-mute-drag-result.jpg)
