# UIF-07-30 Escを2回押した後のMarkerとEnter Switch Point

## 原版と比較入力

O。図53を目視した。1280×752 px、96 DPI、停止中のSegment1。第2小節第2拍第3 Gridに上段の赤いMarkerと下段の緑のEnter Switch Pointが縦に並び、x=485の赤い時刻線が両方を通る。上段との交差は淡い赤、下段との交差は暗い緑。Offsetは `00:00:02.800`。本文はEsc 1回目で子、2回目で親が閉じ、2件の位置と上段の選択を保持したと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図53](../../legacy/windows/docs/analysis/original-gui/figures/evt-53-marker-range-cancel.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-30/original-marker-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-30/original.sha256)

L。UIF-07-29で保持したProject2を幅別に複製し、同じRelease実行ファイルをRetina 2×で開いた。第2小節第2拍第3 Gridの上段を右クリックし、下キーで `Mark Range`、右キーで子メニューの `Measures` へ移動した。[比較入力](ui-fidelity-uif-07-29-2026-11-16.md#保存値と判定) · [子メニュー表示](../../local/evidence/ui-fidelity/UIF-07-30/wide-child.jpg)

## 2回目のEscとTimelineの復帰

L。1280／900 ptの両幅で、Esc 1回目は子だけが閉じて親の `Mark Range` にフォーカスが戻った。2回目で親が閉じ、時刻線とステータス表示は `2:2:461`、Offset `00:00:02.800` に留まった。直後のF11でType `Marker`、Measure／Beat／Grid／Tick `2／2／3／0` のPropertiesが開いた。同じ操作を繰り返した別の試行では、2回目のEscの直後にOption＋→／←が効き、カーソルが4301→4302→4301 clocksと移動した。[1回目のEsc](../../local/evidence/ui-fidelity/UIF-07-30/narrow-first-escape.txt) · [2回目のEsc](../../local/evidence/ui-fidelity/UIF-07-30/narrow-second-escape.txt) · [F11で開いたMarker](../../local/evidence/ui-fidelity/UIF-07-30/narrow-properties.jpg) · [カーソル入力](../../local/evidence/ui-fidelity/UIF-07-30/narrow-option-right.txt)

L。上段は赤い9×10 pt、下段は緑の9×9 ptで、時刻線は各矩形の左から3 ptを通った。撮影ポインターがEsc直後の矩形に重なるため、矩形と交差色の測定には同じ選択のままPropertiesを閉じた画像を使った。両幅ともUIF-07-28の対応範囲2,162画素と一致した。原版の交差色は上段 `(255, 209, 204)`、下段 `(0, 76, 13)`。Macは上段 `(255, 181, 186)`、下段 `(0, 94, 23)` だった。[1280 ptの拡大](../../local/evidence/ui-fidelity/UIF-07-30/wide-marker-crop.png) · [900 ptの拡大](../../local/evidence/ui-fidelity/UIF-07-30/narrow-marker-crop.png)

## 保存値と判定

L・D。両幅で通常終了した。`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻は入力と一致した。Group 1の `LIST:MARK` は `play` と `vals` を4224 clocksに各1件保持し、Lyricの2件と他トラックも保持した。Transport起動は0回。使用した実行ファイルの機械語をReleaseビルドと照合し、CTest 145件が成功した。[画像とRIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-30/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-30/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-30/ctest-release.log)

図53を目視し、MarkerとMute資料は累計9/27。両幅で2回のEsc、上段の選択、上下の矩形と時刻線、Timelineへのキー入力、F11と保存値を既存実装で受け入れた。交差色の残差を記録した。次は図54のPChannel 2の空セルから、Muteメニューの項目と有効状態を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-54-mute-empty-menu.jpg)
