# UIF-07-47 別起動後のEnter Switch Point Properties

## 原版と比較入力

O。図78を目視した。391×200 px、96 DPI。別起動後にLyric Propertiesを開いたまま下段を選ぶと、タイトルと1タブが `Marker/Enter Switch Point` に切り替わる。Typeは `Enter Switch Point`。Measure・Beat・Grid・Tickは `2／2／3／0` で、各数値欄にスピンがある。図はProperties窓の切り出しで、窓のデスクトップ上の座標は保留とした。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の保存・別起動](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#保存別起動での照合) · [図78](../../legacy/windows/docs/analysis/original-gui/figures/evt-78-reopened-switch-point-properties.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-47/original.sha256)

## 同じ窓の追従とフォーカス

L。UIF-07-46のProject2を幅別に複製し、別プロセスでSegment1を開いた。1280 ptと900 ptでLyricを選んでF11を押し、`歌詞 A`、Start Time `2:2:0`、Belongs To `2:2` とBefore Time Stampを確認した。Lyric窓を閉じずにTimeline下段を直接クリックすると、Timelineへフォーカスが移った。次に表示中の窓のタイトルバーを押し、同じ窓が391×200 ptでタイトル・1タブ・Typeを切り替え、4欄に `2／2／3／0` を出すことを確認した。既存コードは選択更新で同じ `PropertiesWindow` の内容とタイトルを更新する。比較では画像のTypeと下段の赤を検査し、同じ時刻の上段を選んだ座標の試行を区別した。ネイティブタイトルバー、字形、枠とスピンの濃淡には原版との差が残る。[比較入力](ui-fidelity-uif-07-46-2026-11-16.md#保存値と判定) · [窓の更新処理](../../apps/desktop/src/Main.cpp#L2523) · [900 ptのLyric](../../local/evidence/ui-fidelity/UIF-07-47/narrow-lyric-1x.png) · [1280 ptの下段Properties](../../local/evidence/ui-fidelity/UIF-07-47/wide-marker-properties-1x.png) · [900 ptの下段Properties](../../local/evidence/ui-fidelity/UIF-07-47/narrow-marker-properties-1x.png)

L。1280 ptは閉じるボタン、900 ptはCommand＋Wで窓を閉じた。両幅でTimelineへフォーカスが戻り、上段の青、選択した下段の赤、Offset `00:00:02.800`、PChannel 2〜5と `X`・`6` を保持した。直後のOption＋左右で編集位置が4301→4302→4301 clocksと移動した。選択した位置はセル内の編集位置で、Propertiesのイベント開始は4224 clocks。[900 ptのTimeline](../../local/evidence/ui-fidelity/UIF-07-47/narrow-closed-crop.png) · [900 ptのフォーカス](../../local/evidence/ui-fidelity/UIF-07-47/narrow-closed.txt) · [1280 ptのOption＋右](../../local/evidence/ui-fidelity/UIF-07-47/wide-option-right.txt)

## 保存値と判定

L・D。3ファイルの内容・更新時刻が入力に一致した。RIFFのGroup 1には `play` と `vals` が各1件、同じ4224 clocksに残り、Lyricの2件、Groove、Muteの区間、Remapと一覧1〜16を保持した。今回の切替と復帰は現行Releaseで受け入れた。Releaseのビルドを確認し、CTest 145件が成功した。[画像とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-47/verification.json) · [Releaseビルド確認](../../local/evidence/ui-fidelity/UIF-07-47/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-47/ctest-release.log)

図78を目視し、MarkerとMute資料は累計26/27。次は図79に沿って、下段のPropertiesを開いたまま同じGridの上段を選び、Typeが `Marker` に切り替わることを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-79-reopened-marker-properties.jpg)
