# UIF-07-28 挿入済みの上段Markerの右クリックメニュー

## 原版と比較入力

O。図50を目視した。96 DPIで218×359 pxのメニューに14項目と5本の区切り線がある。上段にMarkerがある状態で `Insert Marker` は灰色、`Delete` は有効。`Paste` と `Cycle Markers` も灰色。`Paste` とMark／Unmarkの4項目は、右に細い山形の矢印を持つ。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図50](../../legacy/windows/docs/analysis/original-gui/figures/evt-50-marker-upper-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-28/original.sha256)

L。UIF-07-27で上下各1件を保持したProject2を幅別に複製した。変更前のReleaseをRetina 2×で開き、停止中のSegment1で第2小節第2拍第3 Gridの上段を右クリックした。変更前も挿入は無効、削除は有効で、14項目と区切り線の順は原版と同じだった。右矢印5つは塗りつぶした三角形で、メニューの左端から205〜208.5 ptにあった。[比較入力](ui-fidelity-uif-07-27-2026-11-16.md#保存値と判定) · [変更前のメニュー](../../local/evidence/ui-fidelity/UIF-07-28/baseline-menu-crop.png)

## メニューの描画と操作

I・L。MarkerとEnter Switch Pointが共用するメニューに、線で描く山形の矢印を適用した。`Mark All` の矢印は原版の左端から197〜201 px、修正後は197.5〜201.5 pt。両幅で、上下から中央の先端へ向かう5つの線、無効な `Paste` の灰色、5本の区切り線と14項目の順序を照合した。メニューの外寸は218×357 pt。[描画の実装](../../apps/desktop/src/appearance/ProducerLook.cpp#L1057) · [適用先](../../apps/desktop/src/editors/Timeline.cpp#L3308) · [1280 pt](../../local/evidence/ui-fidelity/UIF-07-28/wide-menu-crop.png) · [900 pt](../../local/evidence/ui-fidelity/UIF-07-28/narrow-menu-crop.png)

L。1280／900 ptの両幅で `Insert Marker` をクリックしても親メニューが開いたままで、`Delete` は有効だった。Escで閉じると上段の選択と時刻線は `2:2:461`、Offset `00:00:02.800` に留まった。Option＋→／←で時刻線を1 tick進めて戻し、F11でType `Marker`、Measure／Beat／Grid／Tick `2／2／3／0` のPropertiesを開いた。初期フォーカスはタブにあり、窓を閉じるとTimelineに戻った。上段の赤いMarker、下段の緑のEnter Switch Point、交差部の時刻線はUIF-07-27の対応範囲と画素が一致した。[無効項目のクリック後](../../local/evidence/ui-fidelity/UIF-07-28/narrow-disabled-insert.txt) · [Esc後](../../local/evidence/ui-fidelity/UIF-07-28/narrow-escape.txt) · [F11で開いたProperties](../../local/evidence/ui-fidelity/UIF-07-28/narrow-properties.jpg) · [Timelineへの復帰](../../local/evidence/ui-fidelity/UIF-07-28/narrow-closed.txt)

## 保存値と判定

L・D。変更前と修正後の検証用アプリは通常終了した。すべてのコピーで `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻が保存済み入力と一致した。Group 1の `LIST:MARK` に `play` と `vals` が4224 clocksで各1件あり、Lyricの2件と他トラックも保持した。Transport起動は0回。Releaseのコンパイル・リンクとCTest 145件が成功した。[画像とRIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-28/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-28/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-28/ctest-release.log)

図50を目視し、MarkerとMute資料は累計7/27。両幅で `Insert Marker` の無効、`Delete` の有効、親メニューの配置と矢印、Esc後の上段の選択とフォーカスを受入。原版で有効な `Cut`、`Copy`、`Select All`、`Delete Track(s)` はMac版のMarkerメニューでは無効で、Markerのクリップボード・全選択とトラック削除が未接続のため保留。挿入は原版の `Ins` とMac版の `⌥↵` の差があり、字形と外寸の高さにも差がある。次は図51の `Mark Range` の子メニューと、Esc 1回目の復帰先を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-51-marker-range-menu.jpg)
