# UIF-07-46 保存した4トラックを別起動で開く

## 原版と比較入力

O。図75を目視した。1280×752 px、96 DPI。別起動でSegment1を開くと、Groovesに `Fill (2-4) [Seq]`、Lyricに第2小節の文字、Markerの同じGridに上段の青と下段の緑が表示される。Muteの表示はPChannel 2〜5で、PChannel 2の第2小節第2・第4拍に `X`、PChannel 3の第2拍から `6` が見える。時刻線は先頭x=275、Offsetは `00:00:00.000`。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の保存・別起動](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#保存別起動での照合) · [図75](../../legacy/windows/docs/analysis/original-gui/figures/evt-75-four-tracks-reopened.jpg) · [原版の4トラック](../../local/evidence/ui-fidelity/UIF-07-46/original-four-tracks-crop.png)

## 4トラックと再開位置

L。UIF-07-45で保存したProject2と幅別の表示設定を複製した。別プロセスでSegment1を開き、1280 ptと900 ptで `Fill (2-4) [Seq]`、Lyricの `歌詞 A`、Markerの青と緑、50 ptのMute欄とPChannel 2〜5を確認した。4/4から6/8を含む1280 ptの39拍、900 ptの18拍で `X` の2箇所と `6` の開始位置を照合した。フォント、枠・背景とMarker下段の緑には外観差が残る。下段内部のRGB中央値は原版 `(5,253,0)`、Mac `(41,237,65)` だった。[比較入力](ui-fidelity-uif-07-45-2026-11-16.md#保存値と別起動) · [1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-46/wide-reopened-crop.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-46/narrow-reopened-crop.png)

I・L。Macの製品動作は、Projectと文書にひも付いた表示設定にある4219 clocksを読み、Offset `00:00:02.746` から再開した。既に受け入れた別起動時の編集位置復元を維持し、原版の先頭開始との差を記録した。900 ptの対照では検証用設定を複製してカーソルだけを0にし、同じProjectを別プロセスで開いた。Offset `00:00:00.000` と先頭の線を確認し、時刻線の近傍を除く検査領域の画素と、4トラック・表示位置は一致した。[表示設定の保存](../../apps/desktop/src/Main.cpp#L2750) · [編集位置の復元](../../apps/desktop/src/editors/Timeline.cpp#L7909) · [編集位置復元の受入記録](ui-fidelity-uif-07-07-2026-11-16.md#保存値と別起動) · [カーソル0の対照](../../local/evidence/ui-fidelity/UIF-07-46/narrow-start-reopened-crop.png) · [対照の時刻とスクロール位置](../../local/evidence/ui-fidelity/UIF-07-46/narrow-start-reopened.txt)

## 保存値と判定

L・D。`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は再起動前後で内容・更新時刻が一致した。RIFFを読み、GrooveのFillを3072 clocks、Lyricを2件、Markerの `play`・`vals` を各4224 clocks、Muteを2区間、PChannel 3から6へのRemapを3840 clocks、PChannel一覧を1〜16で確認した。Remapの終了は前ケースと同じ各素材のSegment末尾。Releaseビルドを確認し、CTest 145件が成功した。[画像とRIFFの照合](../../local/evidence/ui-fidelity/UIF-07-46/verification.json) · [Releaseビルド確認](../../local/evidence/ui-fidelity/UIF-07-46/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-46/ctest-release.log)

図75を目視し、MarkerとMute資料は累計25/27。次は図78に沿って、別起動後の下段を選び、Propertiesが `Enter Switch Point` のTypeと時刻に追従することを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-78-reopened-switch-point-properties.jpg)
