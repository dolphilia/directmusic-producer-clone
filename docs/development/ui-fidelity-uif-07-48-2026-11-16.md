# UIF-07-48 別起動後の上段Marker Properties

## 原版と比較入力

O。図79を目視した。391×200 px、96 DPI。別起動後に同じGridの下段から上段を選ぶと、`Marker/Enter Switch Point Properties` のタイトルと1タブは同じで、Typeが `Marker` に切り替わる。Measure・Beat・Grid・Tickは `2／2／3／0` で、各欄にスピンがある。図は窓の切り出しで、デスクトップ上の窓位置は保留とした。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の保存・別起動](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#保存別起動での照合) · [図79](../../legacy/windows/docs/analysis/original-gui/figures/evt-79-reopened-marker-properties.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-48/original.sha256)

## 上段への切り替えとTimelineへの復帰

L。UIF-07-47のProject2を幅別に複製し、別プロセスでSegment1を開いた。両幅で下段を選んでF11を押し、`Enter Switch Point` を表示した。浮動窓を開いたまま同じGridの上段をクリックするとTimelineがフォーカスを受け取り、窓のTypeが `Marker` に切り替わった。窓を前面にして391×200 pt、同じタイトル・タブ、時刻 `2／2／3／0` を画像とアクセシビリティ表示で照合した。1280 ptでは上下段の往復も確認した。既存コードは同じ `PropertiesWindow` を更新する。ネイティブタイトルバー、字形、枠とスピンの濃淡に原版との差が残る。[比較入力](ui-fidelity-uif-07-47-2026-11-16.md#保存値と判定) · [窓の更新処理](../../apps/desktop/src/Main.cpp#L2523) · [900 ptの下段](../../local/evidence/ui-fidelity/UIF-07-48/narrow-lower-stable-1x.png) · [1280 ptの上段](../../local/evidence/ui-fidelity/UIF-07-48/wide-upper-properties-1x.png) · [900 ptの上段](../../local/evidence/ui-fidelity/UIF-07-48/narrow-upper-properties-1x.png)

L。1280 ptは閉じるボタン、900 ptはCommand＋Wで閉じた。Timelineにフォーカスが戻り、上段の赤、下段の緑、Offset `00:00:02.800`、PChannel 2〜5と `X`・`6` を保持した。直後のOption＋左右で編集位置が4301→4302→4301 clocksと移動した。Propertiesで表示したイベント開始は4224 clocks。[900 ptのTimeline](../../local/evidence/ui-fidelity/UIF-07-48/narrow-closed-crop.png) · [900 ptのフォーカス](../../local/evidence/ui-fidelity/UIF-07-48/narrow-closed.txt) · [1280 ptのOption＋右](../../local/evidence/ui-fidelity/UIF-07-48/wide-right.txt)

## 保存値と判定

L・D。3ファイルの内容・更新時刻が入力に一致した。RIFFのGroup 1に `play` と `vals` が各1件、同じ4224 clocksにあり、Lyricの2件、Groove、Muteの区間、Remapと一覧1〜16を保持した。両幅の切り替えと復帰は現行Releaseで受け入れた。Releaseのビルドを確認し、CTest 145件が成功した。[画像とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-48/verification.json) · [Releaseビルド確認](../../local/evidence/ui-fidelity/UIF-07-48/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-48/ctest-release.log)

図79を目視した。MarkerとMute資料の27図をUIF-07-22〜48の記録に1件ずつ対応させた。次はParameter Control Trackの基礎資料へ進み、FarmGameProjectを開く際の原版の警告を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [Parameter Controlの資料](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#作業用プロジェクトを開く)
