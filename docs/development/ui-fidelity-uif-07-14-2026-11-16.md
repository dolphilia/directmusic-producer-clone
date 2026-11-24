# UIF-07-14 第2拍と第3拍に並ぶLyricラベル

## 原版と比較入力

O。図34を目視した。1280×752 pxの画面で、第2小節の拍境界はx=463、500、538。第2拍の先行ラベルは黒字で、日本語部分は入力欄と字形が異なり、第3拍との境界で切れている。第3拍の `Lyric B` は暗い選択内に白字。x=516の時刻線は選択内が青緑、外が赤で、Offsetは `00:00:03.261`。本文は両方の所属が第2拍の状態でも、開始時刻に従って別々の拍にラベルが並ぶと記す。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#start-time-と-belongs-to同じ拍の切り替え) · [図34](../../legacy/windows/docs/analysis/original-gui/figures/evt-34-lyric-adjacent-labels.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-14/original-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-14/original.sha256)

L。UIF-07-13の保存版を1280／900 ptへ複製した。macOS 15.6.1、Retina 2×、最大化したSegment1の子窓、再生停止時で比較した。比較用Releaseの実行ファイルはUIF-07-13と全バイト一致した。[前ケースの保存値](ui-fidelity-uif-07-13-2026-11-16.md#保存別起動と判定) · [前ケースの表示](../../local/evidence/ui-fidelity/UIF-07-14/before-crop.png)

## 通常倍率と選択

L。両幅で第3拍の先頭から16 pt右を選び、F11で開いた `Lyric B` のPropertiesを閉じた。Macの拍境界はx=459、496、534 pt。第2拍に黒い `歌詞 A`、第3拍に白い `Lyric B` が末尾まで収まった。第3拍の38 ptの暗い選択内では青緑、外では赤い時刻線がx=512 ptに残った。画面表示は `2:3:328`（4936 clocks）、Offset `00:00:03.261`。第2拍へ移ると白字と暗い選択も移り、第3拍を選び直すと戻った。1280 ptでは閉じるボタン、900 ptではCmd＋WでTimelineにフォーカスが戻った。[1280 ptの第3拍](../../local/evidence/ui-fidelity/UIF-07-14/wide-b-closed-crop.png) · [900 ptの第3拍](../../local/evidence/ui-fidelity/UIF-07-14/narrow-b-closed-crop.png) · [900 ptの第2拍](../../local/evidence/ui-fidelity/UIF-07-14/narrow-a-closed-crop.png)

L。各拍を選んでF11を押すと、`歌詞 A` は開始 `2:2:0`、所属 `2:2`、Before Time Stamp、`Lyric B` は開始 `2:3:0`、所属 `2:2`、At Time Stampと確認できた。ラベルの位置とF11の対象は開始した拍に従った。[第2拍のProperties](../../local/evidence/ui-fidelity/UIF-07-14/wide-a-properties.txt) · [第3拍のProperties](../../local/evidence/ui-fidelity/UIF-07-14/wide-b-return-properties.txt)

## 縮小とファイル

L。両幅で横縮小を2回行うと1拍24 ptになった。第2拍のラベルは先頭の `歌` まで表示され、第3拍の表示へ重ならなかった。第3拍の `Lyric B` は隣の空の拍へ伸び、選択背景はx=415〜451 pt、末尾の `B` と途中の拍線が見えた。縮小時も両拍を選んでF11で全文と時刻を確認できた。拡大を2回行うと通常倍率に戻り、先行ラベルも末尾まで表示された。[縮小時の第2拍](../../local/evidence/ui-fidelity/UIF-07-14/narrow-zoom-a-closed-crop.png) · [縮小時の第3拍](../../local/evidence/ui-fidelity/UIF-07-14/narrow-zoom-b-closed-crop.png) · [縮小時の歌詞 AのProperties](../../local/evidence/ui-fidelity/UIF-07-14/narrow-zoom-a-properties.txt) · [元の倍率](../../local/evidence/ui-fidelity/UIF-07-14/narrow-restored-closed-crop.png)

L・D。両幅のプロセスは通常終了し、`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻はそれぞれの入力と一致した。Lyricの開始は3840／4608 clocks、所属は両方3840 clocks、Timingは8／16を保持した。現行Releaseの機械語は比較用Releaseと一致し、`cue_codec`、`transport_cues` を含むCTest 145件が成功した。比較中のTransport起動は0回。[画像とファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-14/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-14/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-14/ctest-release.log)

図34を目視し、GrooveとLyric資料は累計14/21。通常倍率と縮小時の境界、時刻線、各拍の選択とF11を既存実装で受入。日本語部分の字形と原版の境界での切れ方、原版の横縮小時の表示と時刻線が移った入力順は保留。次は図37で開始のBeatとTickを変えた際の所属拍の連動を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-37-lyric-same-beat.jpg)
