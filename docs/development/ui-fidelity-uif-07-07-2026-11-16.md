# UIF-07-07 第2小節のFillラベルと選択範囲

## 原版と比較入力

O。図20を目視した。1280×752 pxの画面で、白字の `Fill (2-4) [Seq]` が第2小節の先頭にある。黒に近い選択はx=425〜574の150 pxで、両端は白く、第2〜4拍の縦線が中に見える。時刻線は小節頭の21 px右のx=446にあり、行の外では赤、選択内では青緑。Offsetは `00:00:02.279`。Groovesの見出しは淡紫から白、選択の外のセルは淡黄から白に変化する。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#groove-level-と繰り返し) · [図20](../../legacy/windows/docs/analysis/original-gui/figures/evt-20-groove-label.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-07/original.sha256)

L。UIF-07-06の確定保存版を幅別に複製した。macOS 15.6.1、Retina 2×のReleaseで、最初の4/4小節の幅を150 ptとした。変更前も白字ラベルと第2小節全体の黒い選択を表示した。小節内をクリックすると時刻線は小節頭に移り、Offsetは `00:00:02.000`。選択内の拍線は黒い背景で隠れ、Groovesの見出しは淡黄色だった。[比較入力と保存値](ui-fidelity-uif-07-06-2026-11-16.md#保存undoredo別起動) · [変更前のTimeline](../../local/evidence/ui-fidelity/UIF-07-07/baseline-timeline-crop.png)

## ラベル・拍線・時刻線

I・L。イベントがあるGrooves小節には濃紺から黒への背景、白い両端と淡い拍線を描き、見出しと選択外の行に濃淡を付けた。ラベルは既存のセリフ体で小節端の1 pt右に寄せた。小節内のクリック位置を時刻線に使い、選択はトラックの拍子から小節単位で求める。値だけを変えたときも時刻線の位置を保ち、選択内では青緑で描く。[Groovesの描画](../../apps/desktop/src/editors/Timeline.cpp#L4917) · [クリック位置とイベント選択](../../apps/desktop/src/editors/Timeline.cpp#L5654) · [値の編集](../../apps/desktop/src/editors/Timeline.cpp#L7141)

L。1280／900 ptの両方で第2小節の先頭から21 pt右をクリックし、F11でPropertiesを開き、閉じるボタンでTimelineへ復帰した。150 ptの選択内に白字ラベルと3本の拍線が見え、時刻線は `2:1:430`、Offsetは `00:00:02.279`。同じ横位置でルーラーをクリックすると黒い選択が消え、ラベルは黒字になった。Groovesを選び直すと白字に戻った。900 ptでは第4拍から選んでもラベルと選択範囲を保持し、空の第1小節へ移ると時刻線はその小節頭に移った。[1280 ptの閉じた後](../../local/evidence/ui-fidelity/UIF-07-07/wide-timeline-crop.png) · [900 ptの選択解除](../../local/evidence/ui-fidelity/UIF-07-07/narrow-deselected.jpg) · [第4拍から選択](../../local/evidence/ui-fidelity/UIF-07-07/narrow-late.jpg) · [空の第1小節](../../local/evidence/ui-fidelity/UIF-07-07/narrow-empty.txt)

## 保存値と別起動

L・D。1280 ptでLevelを3から4に一時変更しても、時刻線は `2:1:430` に残った。Undoで未保存印が消え、再選択すると `Fill (2-4) [Seq]` に戻った。両幅の別PIDでは時刻線と黒字ラベルを復元し、第2小節を選んでF11を押すとFill、Level 3、±1、Sequential from Firstを表示した。閉じたあとの白字ラベルと選択も確認した。3ファイルはそれぞれ比較入力と内容・更新時刻が一致し、`cmnd` のイベントは3072 clocksを保持した。Releaseビルドと `command_codec`、`transport_cues` を含むCTest 145件が成功した。[値の変更と時刻線](../../local/evidence/ui-fidelity/UIF-07-07/wide-level-cursor.txt) · [Undo後](../../local/evidence/ui-fidelity/UIF-07-07/wide-level-undone.txt) · [1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-07/wide-reopened-properties.txt) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-07/narrow-reopened-selected.jpg) · [画面と保存値の独立照合](../../local/evidence/ui-fidelity/UIF-07-07/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-07/ctest-release.log)

図20を目視し、GrooveとLyric資料は累計7/21。ラベル、小節選択、拍線と時刻線の位置関係を修正して受入。原版で時刻線が21 px右へ移った入力手順、選択解除・値編集時の時刻線、字形とルーラーの差は保留。次は図21でイベントのある同じ小節の右クリックメニューを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-21-groove-occupied-measure.jpg)
