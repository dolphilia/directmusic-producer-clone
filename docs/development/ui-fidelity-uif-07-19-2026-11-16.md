# UIF-07-19 Cycle Lyricsで同じ拍の1件目に切り替える

## 原版と比較入力

O。図41を目視した。1280×752 px、96 DPI、停止中のSegment1。本文では、第2小節第2拍でCycle Lyricsを選ぶと同じ拍の1件目に切り替わる。図では第2拍の左端x=464から右端の拍線x=500を越えてx=507まで暗い背景が続き、白字のラベルが1件表示される。時刻線はx=484で選択内が青緑、行外が赤。Offsetは `00:00:02.786`。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#start-time-と-belongs-to同じ拍の切り替え) · [図41](../../legacy/windows/docs/analysis/original-gui/figures/evt-41-lyric-cycle.jpg) · [原版の該当箇所](../../local/evidence/ui-fidelity/UIF-07-19/original-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-19/original.sha256)

L。UIF-07-18の確定版を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。停止中のSegment1で `Lyric B` を選び、開始 `2:2:1`、所属 `2:2`、At Time StampをF11で確認した。Propertiesを閉じ、第2拍の左端から21 pt右をクリック位置として比較した。[比較入力](ui-fidelity-uif-07-18-2026-11-16.md#保存値と判定) · [切替前のLyric B](../../local/evidence/ui-fidelity/UIF-07-19/wide-b-properties.txt)

## 切替とフォーカス

L。1280／900 ptの両方で第2拍を右クリックし、Cycle Lyricsを1回選ぶと `Lyric B` が `歌詞 A` に切り替わった。1件分の白い斜体ラベルで、末尾の `A` まで表示された。第2拍の選択範囲は37 ptで、暗い背景はラベルの幅に合わせて右へ2 pt延びた。図41では拍線から右へ8 px延びている。時刻線は `2:2:440`（4280 clocks）に留まり、Offset `00:00:02.786` と青緑／赤の表示を保持した。[切替前の表示](../../local/evidence/ui-fidelity/UIF-07-19/wide-b-before-crop.png) · [1280 ptの切替後](../../local/evidence/ui-fidelity/UIF-07-19/wide-a-after-crop.png) · [900 ptの切替後](../../local/evidence/ui-fidelity/UIF-07-19/narrow-a-after-crop.png)

L。切替直後のOption＋→／←で、両幅ともTimelineの時刻線が1 tick進んで元へ戻った。クリックを挟まずF11を押すと `歌詞 A`、開始 `2:2:0`、所属 `2:2`、Before Time Stampが表示された。Propertiesを閉じても同じラベルと時刻線が残った。[900 ptのキー入力](../../local/evidence/ui-fidelity/UIF-07-19/narrow-right.txt) · [F11で開いた値](../../local/evidence/ui-fidelity/UIF-07-19/narrow-a-properties.txt) · [閉じた後の表示とフォーカス](../../local/evidence/ui-fidelity/UIF-07-19/narrow-final.txt)

## 保存値と判定

L・D。通常終了後、両幅で `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻が入力に一致した。RIFFの `lyrh`／`lyrn` で、`歌詞 A` は開始／所属3840／3840 clocksとTiming 8、`Lyric B` は3841／3840 clocksとTiming 16を保持した。Transport起動は0回。比較実行ファイルはUIF-07-18と全バイト一致し、現行Releaseの機械語も一致した。Release CTest 145件が成功した。[画像・キー入力・RIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-19/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-19/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-19/ctest-release.log)

図41を目視し、GrooveとLyric資料は累計19/21。切替後の同じ拍の選択と1件表示、時刻線、フォーカス、F11とファイル保持を既存実装で受入。字形と選択背景の幅、原版のキー経路は保留。次は図77の保存・別起動後のLyric Propertiesを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-77-lyric-japanese-reopened.jpg)
