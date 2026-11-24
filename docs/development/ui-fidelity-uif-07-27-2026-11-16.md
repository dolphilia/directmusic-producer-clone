# UIF-07-27 上段を選んだ後の赤いMarkerと緑のEnter Switch Point

## 原版と比較入力

O。図49を目視した。1280×752 px、96 DPI、停止中のSegment1。第2小節第2拍第3 Gridに上段の赤いMarkerと下段の緑のEnter Switch Pointが並ぶ。矩形は幅約10 pxで、上段y=365〜374、下段y=376〜384。時刻線はx=485で赤、矩形との交差部は上段で淡い赤、下段で暗い緑。Offsetは `00:00:02.800`。本文は下段が選択された状態から同じ横位置の上段を左クリックしたと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図49](../../legacy/windows/docs/analysis/original-gui/figures/evt-49-marker-select-upper.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-27/original-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-27/original.sha256)

L。UIF-07-26で上下2件を保存したProject2を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。下段を選んでEnter Switch Pointを確認してから、同じx位置の上段を選んだ。変更前も選択の切替とF11は機能した。下段の緑は原版より暗く、下段を横切る時刻線は赤だった。[比較入力](ui-fidelity-uif-07-26-2026-11-16.md#保存別起動と判定) · [変更前の拡大](../../local/evidence/ui-fidelity/UIF-07-27/baseline-upper-closed-crop.png)

## 色の切替、時刻線とフォーカス

I・L。未選択のEnter Switch Pointを明るい緑で描き、時刻線との交差部は暗い緑にした。下段内部のRGB中央値は原版が `(9, 235, 48)`、変更前が `(31, 133, 58)`、変更後が `(41, 237, 65)`。交差部は原版が `(0, 91, 48)`、変更前が `(130, 63, 46)`、変更後が `(0, 94, 23)` だった。下段を選んだ状態では、上下の矩形と時刻線の画素がUIF-07-26の比較画像の同範囲と一致した。[描画の実装](../../apps/desktop/src/editors/Timeline.cpp#L5050) · [下段選択の対照](../../local/evidence/ui-fidelity/UIF-07-27/wide-lower-closed-crop.png) · [画素の測定結果](../../local/evidence/ui-fidelity/UIF-07-27/verification.json)

L。1280／900 ptの両幅で、上段をクリックするとGrid先頭x=478 ptに赤い9×10 ptと緑の9×9 ptが揃った。時刻線はx=481 ptの `2:2:461`（4301 clocks）にあり、Offset `00:00:02.800` を保持した。上段選択直後もPropertiesを閉じた後もTimelineにフォーカスがあった。900 ptではOption＋→／←で時刻線を1 tick進めて戻した。F11は下段の `Enter Switch Point` から上段の `Marker` へ切り替わり、`2／2／3／0` を保った。クリック直後は操作ポインターが矩形に重なるため、画素測定には同じ選択のままF11で窓を開閉した画像を使った。[1280 ptの拡大](../../local/evidence/ui-fidelity/UIF-07-27/wide-upper-closed-crop.png) · [900 ptの拡大](../../local/evidence/ui-fidelity/UIF-07-27/narrow-upper-closed-crop.png) · [クリック直後のフォーカス](../../local/evidence/ui-fidelity/UIF-07-27/narrow-upper-selected.txt) · [F11で開いたMarker](../../local/evidence/ui-fidelity/UIF-07-27/narrow-upper-properties.jpg)

## 保存値と判定

L・D。通常終了後、変更前と修正版の全コピーで `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容・更新時刻が保存済み入力と一致した。Group 1の `LIST:MARK` は `play` と `vals` を4224 clocksに各1件保持した。Transport起動は0回。Releaseをコンパイル・リンクし、`cue_codec` と `transport_cues` を含むCTest 145件が成功した。[画像とRIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-27/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-27/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-27/ctest-release.log)

図49を目視し、MarkerとMute資料は累計6/27。上段選択に伴う赤・緑への切替、矩形と時刻線、フォーカス・F11、文書の保持を修正して受入。矩形幅約1論理単位の差、色と字形の残差、原版のキー操作順は保留。次は図50の挿入済み上段の右クリックメニューを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-50-marker-upper-menu.jpg)
