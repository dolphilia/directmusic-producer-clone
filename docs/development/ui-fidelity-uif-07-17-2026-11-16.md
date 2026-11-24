# UIF-07-17 同じ拍にある2件のうち選択したLyricの表示

## 原版と比較入力

O。図39を目視した。1280×752 pxの画面で、第2小節第2拍の暗い選択はx=464〜499にあり、白い斜体の `Lyric B` が単独で表示される。第3拍付近のx=516に赤い時刻線が残り、Offsetは `00:00:03.261`。本文は、2件が同じ拍に揃った後も選択が1拍で、時刻線が直前にクリックした第3拍付近に残ったと記す。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#start-time-と-belongs-to同じ拍の切り替え) · [図39](../../legacy/windows/docs/analysis/original-gui/figures/evt-39-lyric-same-display-cell.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-17/original-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-17/original.sha256)

L。UIF-07-14の第2拍と第3拍に並ぶ保存版を幅別に複製した。macOS 15.6.1、Retina 2×、停止中のSegment1を比較した。変更前の1280 ptでも、第2拍への移動後は `Lyric B` だけが白い太斜体で表示され、時刻線は第3拍のクリック位置に残った。比較入力はUndoで戻し、3ファイルを保持した。[隣接する2件の保存値](ui-fidelity-uif-07-14-2026-11-16.md#縮小とファイル) · [変更前の拡大](../../local/evidence/ui-fidelity/UIF-07-17/baseline-closed-crop.png)

## 斜体、選択とフォーカス

I・L。同じ拍に複数のLyricがあるときのセリフ体を12 ptの太斜体から13 ptの標準ウェイトの斜体に変更した。1280 ptはスピン、900 ptは↑／↓で、同じProperties窓のままTickを上げ、開始Beatを下げ、所属Beatを上げた。別々だった2件は第2拍に揃い、選択中の `Lyric B` が白い斜体で、末尾の `B` まで表示された。[ラベル描画の実装](../../apps/desktop/src/editors/Timeline.cpp#L5062) · [1280 ptの閉じた後](../../local/evidence/ui-fidelity/UIF-07-17/wide-closed-crop.png) · [900 ptの閉じた後](../../local/evidence/ui-fidelity/UIF-07-17/narrow-closed-crop.png)

L。Macの選択はx=459〜495の37 ptで、第3拍は淡黄色のままだった。赤い時刻線は第3拍の先頭から16 pt右のx=512で、`2:3:328`（4936 clocks）とOffset `00:00:03.261` を表示した。1280 ptでは閉じるボタン、900 ptではCmd＋WでTimelineにフォーカスが戻った。クリックを挟まずF11を押すと `Lyric B`、開始 `2:2:1`、所属 `2:2`、At Time Stampを表示した。[閉じた後の時刻とフォーカス](../../local/evidence/ui-fidelity/UIF-07-17/narrow-closed.txt) · [そのままF11で開いた値](../../local/evidence/ui-fidelity/UIF-07-17/narrow-held.txt)

## 保存と判定

L・D。再現操作後に保存した両幅のSegment1.sgpは、UIF-07-16の確定版と全バイト一致した。隣接状態からの最終差分は `Lyric B` の開始時刻の2バイトで、4608から3841 clocksに変わった。所属は両方3840 clocksで、Timingは `歌詞 A` が8、`Lyric B` が16。先行歌詞のレコード、他の9トラックとSegment2を保持し、PROの差はSegment1参照の更新時刻のみだった。[RIFFと画像の独立照合](../../local/evidence/ui-fidelity/UIF-07-17/verification.json)

L・D。UIF-07-16の確定版の別コピーを両幅で開き、F11で `歌詞 A`、Cycle Lyricsを経由したF11で `Lyric B` の時刻とTimingを照合した。操作後の3ファイルの内容・更新時刻は確定版と一致した。Releaseのコンパイル・リンク、`cue_codec`、`transport_cues` を含むCTest 145件が成功した。比較中のTransport起動は0回。[確定版の歌詞 A](../../local/evidence/ui-fidelity/UIF-07-17/saved-narrow-a.txt) · [確定版のLyric B](../../local/evidence/ui-fidelity/UIF-07-17/saved-narrow-b.txt) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-17/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-17/ctest-release.log)

図39を目視し、GrooveとLyric資料は累計17/21。選んだ1件の斜体表示、第2拍の選択と第3拍の時刻線、フォーカスと保存値を受入。字形、文字の縦位置、アンチエイリアスの差と、原版のキー経路は保留。次は図40の同じ拍を開いたときのメニューを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-40-cycle-lyrics-menu.jpg)
