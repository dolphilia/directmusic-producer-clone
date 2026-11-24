# UIF-07-26 Propertiesを閉じた後の上下2件の表示

## 原版と比較入力

O。図48を目視した。1280×752 px、96 DPI、停止中のSegment1。第2小節第2拍第3 Gridに上段の青いMarkerと下段の赤いEnter Switch Pointが並ぶ。両方とも幅は約10 pxで、上段はy=365〜374、下段はy=376〜384。時刻線はx=485で上段を青緑、下段を淡い赤で横切り、行外は赤。Offsetは `00:00:02.800`。本文には下段に挿入してPropertiesを閉じた状態とある。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図48](../../legacy/windows/docs/analysis/original-gui/figures/evt-48-marker-and-switch-point.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-26/original-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-26/original.sha256)

L。UIF-07-25で保持した上段1件のProject2を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。下段の第3 GridをクリックしてOption＋Returnで挿入した。変更前にも上下の形と下段選択は確認できた。未選択の上段は原版より暗い青で、時刻線が交差する箇所も赤かった。変更前のコピーはUndoで上段1件へ戻した。[比較入力](ui-fidelity-uif-07-25-2026-11-16.md#保存値と判定) · [変更前の拡大](../../local/evidence/ui-fidelity/UIF-07-26/baseline-closed-crop.png)

## 矩形とフォーカス

I・L。未選択の上段Markerを明るい青に変更し、赤い時刻線が青い矩形を通る位置を青緑で描くようにした。青の測定範囲でのRGB中央値は原版が約 `(6, 105, 240)`、変更前が `(37, 79, 159)`、変更後が `(9, 92, 248)`。時刻線との交差部は変更前の `(137, 56, 71)` から約 `(25, 110, 176)` となり、原版の `(15, 120, 162)` に近づいた。[描画の実装](../../apps/desktop/src/editors/Timeline.cpp#L5050) · [画素の測定結果](../../local/evidence/ui-fidelity/UIF-07-26/verification.json)

L。1280／900 ptの両幅で、閉じた後はGrid先頭x=478 ptに上段の青い9×10 pt、下段の赤い9×9 ptが揃った。時刻線は `2:2:461`（4301 clocks）、Offset `00:00:02.800`。1280 ptは閉じるボタン、900 ptはCmd＋WでTimelineにフォーカスが戻った。900 ptではOption＋→／←で時刻線が1 tick進んで戻った。F11では下段の `Enter Switch Point` と `2／2／3／0` が開いた。900 ptの画素測定には、ポインターが矩形から離れたF11後の閉じた画像を使った。[1280 ptの拡大](../../local/evidence/ui-fidelity/UIF-07-26/wide-closed-crop.png) · [900 ptの拡大](../../local/evidence/ui-fidelity/UIF-07-26/narrow-f11-closed-crop.png) · [キー入力](../../local/evidence/ui-fidelity/UIF-07-26/narrow-cursor-right.txt) · [F11の画面](../../local/evidence/ui-fidelity/UIF-07-26/narrow-f11-properties.jpg)

## 保存・別起動と判定

L・D。両幅で保存したSegment1.sgpはUIF-07-25の確認用保存版と全バイト一致した。Group 1の `play` と `vals` は4224 clocksに各1件で、追加されたのは `vals` の16バイト。その他のトラックとSegment2を保持し、Project2.proの差分はSegment1参照のサイズと更新時刻のみだった。別起動では上段が青、未選択の下段が緑で、下段を選ぶと再び赤になった。再起動前後の3ファイルは内容・更新時刻が一致した。Transportの起動は0回。Releaseのコンパイル・リンクとCTest 145件が成功した。[別起動後の下段選択](../../local/evidence/ui-fidelity/UIF-07-26/narrow-reopened-f11-closed-crop.png) · [RIFFと画像の照合](../../local/evidence/ui-fidelity/UIF-07-26/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-26/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-26/ctest-release.log)

図48を目視し、MarkerとMute資料は累計5/27。同じGridでの上下2件の描画、時刻線、フォーカスとF11、保存・別起動を修正して受入。矩形幅の約1論理単位、色の残差、字形と原版のキー経路は保留。次は図49を使い、上段を選んだときの上段赤・下段緑への切替を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-49-marker-select-upper.jpg)
