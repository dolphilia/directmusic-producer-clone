# UIF-07-24 Propertiesを閉じた後の上段Marker

## 原版と比較入力

O。図44を目視した。1280×752 px、96 DPI、停止中のSegment1。第2小節第2拍第3 Gridの上段に約10×10 pxの赤い矩形があり、下段は空。矩形の上端はy=365、下端はy=374で、時刻線はx=485で矩形の途中を通る。行は淡黄色で、見出しに淡紫から白の濃淡がある。Offsetは `00:00:02.800`。本文はInsert Markerで開いたPropertiesを×で閉じたと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図44](../../legacy/windows/docs/analysis/original-gui/figures/evt-44-marker-upper.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-24/original-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-24/original.sha256)

L。UIF-07-23の空のMarkerを含むProject2を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。第3 Gridの先頭から3 pt右で上段メニューを開き、Insert Markerを選んだ。変更前は9×9 ptの暗い赤と灰色の行を描き、時刻線はGrid先頭の `2:2:384`、Offset `00:00:02.750` へ移った。比較コピーはUndoで空へ戻した。[比較入力](ui-fidelity-uif-07-23-2026-11-16.md#保存値と判定) · [変更前の拡大](../../local/evidence/ui-fidelity/UIF-07-24/baseline-closed-crop.png) · [変更前の時刻線](../../local/evidence/ui-fidelity/UIF-07-24/baseline-closed.txt)

## 矩形と時刻線

I・L。Marker行ではクリック時刻をカーソルに使い、挿入時には対象Gridの先頭を保存するようにした。選択したイベントは鮮やかな赤で1 pt高くし、行に淡黄色、見出しに淡紫の濃淡を描く。時刻線は矩形と交差する箇所を淡い赤で描く。空セルでEscを押したときも第3 Grid内のクリック時刻を保ち、イベントは作成されない。[行・矩形と交差の描画](../../apps/desktop/src/editors/Timeline.cpp#L5024) · [空セルからのEsc](../../local/evidence/ui-fidelity/UIF-07-24/wide-empty-escape.txt)

L。1280 ptでは閉じるボタン、900 ptではCmd＋Wで閉じた。両幅で9×10 ptの赤い矩形は第3 Gridの先頭x=478 ptで、下段は空。時刻線はx=481 ptの `2:2:461`（4301 clocks）にあり、図44と同じOffset `00:00:02.800`。Timelineにフォーカスが戻り、900 ptでOption＋→／←により時刻線を1 tick動かして元へ戻せた。両幅のF11はType Markerと `2／2／3／0` を表示した。[1280 ptの拡大](../../local/evidence/ui-fidelity/UIF-07-24/wide-closed-crop.png) · [900 ptの拡大](../../local/evidence/ui-fidelity/UIF-07-24/narrow-closed-crop.png) · [閉じた後のキー入力](../../local/evidence/ui-fidelity/UIF-07-24/narrow-cursor-right.txt) · [F11の値](../../local/evidence/ui-fidelity/UIF-07-24/narrow-f11.txt)

## 保存・別起動と判定

L・D。両幅のSegment1.sgpを保存し、終了時にProject2の参照情報も保存した。`LIST:MARK` は `play` の4224 clocks 1件、`vals` 0件。追加の16バイトを含むSegment1はUIF-07-23で保存した挿入版と全バイト一致し、他の9トラックとSegment2を保持した。Project2.proの差はSegment1参照のサイズと更新時刻のみ。[画像・時刻・RIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-24/verification.json)

L。別プロセスでProject2を開くと、両幅で上段の青いMarkerとOffset `00:00:02.800` が戻った。第3 Gridを選ぶと同じ赤い矩形になり、F11で `2／2／3／0` を維持した。別起動の前後で3ファイルの内容と更新時刻は一致した。Transport起動は0回。Releaseをコンパイル・リンクし、CTest 145件が成功した。[選択前の復元](../../local/evidence/ui-fidelity/UIF-07-24/wide-reopened-crop.png) · [900 ptの別起動・選択後](../../local/evidence/ui-fidelity/UIF-07-24/narrow-reopened-f11-closed-crop.png) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-24/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-24/ctest-release.log)

図44を目視し、MarkerとMute資料は累計3/27。赤い矩形と行選択、Grid先頭とクリック時刻、F11と両幅の保存・別起動を修正して受入。矩形幅の約1論理単位の差、字形と原版のキー経路は保留。描画は上下段で共用し、下段にイベントがある場合は次の資料で照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-47-switch-point-insert.jpg)
