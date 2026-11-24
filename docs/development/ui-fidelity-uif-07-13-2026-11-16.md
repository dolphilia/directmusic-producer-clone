# UIF-07-13 第2の歌詞の所属拍を変更

## 原版と比較入力

O。図33を目視した。391×200 pxのLyric Propertiesに `Lyric B`、Start TimeのBar 2・Beat 3・Tick 0、Belongs ToのBar 2・Beat 2が見える。所属のBeat欄に青い文字選択があり、ポインターは同欄の下スピン付近にある。原版の本文には、第3拍へ挿入した後にBelongs ToのBeatを1下げたとある。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#start-time-と-belongs-to同じ拍の切り替え) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/evt-33-lyric-logical-beat-two.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-13/original.sha256)

L。UIF-07-12で保持したProject2を幅別に複製した。第2拍の `歌詞 A`、開始と所属の `2:2:0`／`2:2`、Before Time Stampを入力として確認した。比較用Releaseの実行ファイルはUIF-07-12の候補と全バイト一致した。[前ケースの保存値](ui-fidelity-uif-07-12-2026-11-16.md#ファイルと判定) · [先行する歌詞](../../local/evidence/ui-fidelity/UIF-07-13/wide-first-lyric.txt)

## 所属拍とフォーカス

L。両幅で第3拍を選び、右クリックメニューのInsertを実行した。1280 ptはメニューをクリックし、900 ptは↓／Returnで選択。Computer UseのmacOS経路では物理Insertキーの入力を送れないため、実機キー経路は保留した。歌詞欄に `Lyric B` をペーストしてReturnで確定し、開始 `2:3:0`、所属 `2:3`、At Time Stampを保存した。[第3拍のメニュー](../../local/evidence/ui-fidelity/UIF-07-13/narrow-insert-menu.txt) · [変更前のProperties](../../local/evidence/ui-fidelity/UIF-07-13/wide-start-and-belongs-three.txt)

L。1280 ptではBelongs To Beatの下スピン、900 ptでは同欄をクリックして↓を押した。両幅の391×200 ptの窓で所属の `2` が選択され、Start Timeは `2:3:0`、TimingはAt Time Stampを保った。1280 ptは閉じるボタン、900 ptはCmd＋Wで閉じ、Timelineにフォーカスが戻った。時刻線は `2:3:0`、Offsetは `00:00:03.000`。[1280 ptのスピン操作後](../../local/evidence/ui-fidelity/UIF-07-13/wide-belongs-two.jpg) · [900 ptの↓操作後](../../local/evidence/ui-fidelity/UIF-07-13/narrow-belongs-two.jpg) · [900 ptの閉じた後](../../local/evidence/ui-fidelity/UIF-07-13/narrow-closed.txt)

## 保存・別起動と判定

L・D。両幅でUndo後に所属 `2:3`、Redo後に `2:2` を確認した。UndoのSegment1.sgpは第2の歌詞を追加した直後、Redoのファイルは所属変更の初回保存と全バイト一致した。所属変更による差は `Lyric B` の `lyrh` の1バイト（`12`→`0f`）。開始は4608 clocks、所属は4608から3840 clocksに変わり、Timing 16を保持した。Group 1の `歌詞 A` のレコード、他の9トラック、Segment2の内容・更新時刻は一致し、PROの差はSegment1参照のサイズと更新時刻のみだった。[Undo](../../local/evidence/ui-fidelity/UIF-07-13/wide-undo-properties.txt) · [Redo](../../local/evidence/ui-fidelity/UIF-07-13/wide-redo-properties.txt) · [RIFFとファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-13/verification.json)

L・D。両幅を別プロセスで開き、第2拍の `歌詞 A` と第3拍の `Lyric B` を個別に選んでF11で時刻とTimingを確認した。別起動後の3ファイルの内容・更新時刻は最後の保存と一致した。比較中のTransport起動は0回。現行Releaseの機械語は比較用Releaseと一致し、`cue_codec`、`transport_cues` を含むCTest 145件がすべて成功した。[別起動の歌詞 A](../../local/evidence/ui-fidelity/UIF-07-13/narrow-reopened-first.txt) · [別起動のLyric B](../../local/evidence/ui-fidelity/UIF-07-13/narrow-reopened-second.txt) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-13/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-13/ctest-release.log)

図33を目視し、GrooveとLyric資料は累計13/21。既存実装の所属拍編集、Undo／Redo、保存・別起動を受入。原版のキー操作とこの中間状態の生SGP、macOSのタイトルバー・字形・選択色の差は保留。次は図34のTimelineに並ぶ2ラベルを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-34-lyric-adjacent-labels.jpg)
