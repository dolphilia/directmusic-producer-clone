# UIF-07-15 開始のBeatとTickを変更して所属拍の連動を照合

## 原版と比較入力

O。図37を目視した。391×200 pxのLyric Propertiesに `Lyric B`、Start TimeのBar 2・Beat 2・Tick 1、Belongs ToのBar 2・Beat 1が見える。開始のBeat欄で `2` が選択され、ポインターは下スピン付近。本文は、第3拍のTickを1上げた後で開始Beatを下げると、所属Beatも1下がったと記す。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#start-time-と-belongs-to同じ拍の切り替え) · [図37](../../legacy/windows/docs/analysis/original-gui/figures/evt-37-lyric-same-beat.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-15/original.sha256)

L。UIF-07-14の保存版を1280／900 ptの比較入力に使用した。開始時の `Lyric B` は開始 `2:3:0`、所属 `2:2`、At Time Stamp。変更前のReleaseでも時刻は連動した。保存済みの歌詞欄は非選択時に白く見え、アクセシビリティには `Lyric B` が残っていた。文字を全選択すると読めた。変更前の試行はUndoして終了し、3ファイルを保持した。[前ケースの保存値](ui-fidelity-uif-07-14-2026-11-16.md#縮小とファイル) · [変更前の歌詞欄](../../local/evidence/ui-fidelity/UIF-07-15/baseline-linked.jpg) · [変更前の値](../../local/evidence/ui-fidelity/UIF-07-15/baseline-linked.txt) · [文字を全選択した状態](../../local/evidence/ui-fidelity/UIF-07-15/baseline-text-selected.jpg)

## 時刻欄と表示

I・L。Lyric入力欄の文字色を黒に指定し、保存済みの歌詞を白い欄に表示した。1280 ptではTickの上スピンとBeatの下スピン、900 ptでは各欄の↑／↓で照合した。Tickを上げると開始 `2:3:1`、所属 `2:2`。開始Beatを下げると開始 `2:2:1`、所属 `2:1`。両幅の391×200 ptの窓で `Lyric B`、開始Beatの選択、At Time Stampを確認した。[文字色の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L1154) · [Tickを上げた直後](../../local/evidence/ui-fidelity/UIF-07-15/wide-tick-one.jpg) · [1280 ptのBeatを下げた直後](../../local/evidence/ui-fidelity/UIF-07-15/wide-linked.jpg) · [900 ptのBeatを下げた直後](../../local/evidence/ui-fidelity/UIF-07-15/narrow-linked.jpg)

L。1280 ptで閉じるボタン、900 ptでCmd＋Wを使うと、Timelineへフォーカスが戻った。編集カーソルは元の `2:3:328`、Offset `00:00:03.261` に残った。クリックを挟まずF11を押すと `Lyric B` と編集後の時刻が開いた。BeatのRedo後は第2拍を選び直し、Cycle Lyricsから `Lyric B` を開いた。[閉じた後のTimeline](../../local/evidence/ui-fidelity/UIF-07-15/narrow-closed.txt) · [そのままF11で開いた値](../../local/evidence/ui-fidelity/UIF-07-15/narrow-held-properties.txt) · [Redo後に開いた値](../../local/evidence/ui-fidelity/UIF-07-15/narrow-redo-beat-properties.txt)

## 保存・別起動と判定

L・D。両幅で2段階のUndo／Redoを行い、各段階を保存した。保存した `Lyric B` の開始／所属は、編集前が4608／3840、Tickの変更後が4609／3840、Beatの変更後が3841／3072 clocks。Tickで開始の1バイトが変わり、Beatで開始と所属の各1バイトが変わった。2回のUndo後は入力と全バイト一致し、Redoの各段階も対応する保存版と一致した。Group 1の `歌詞 A` のレコード、他の9トラック、Segment2を保持した。PROの差はSegment1参照の更新時刻のみだった。[Undoで戻した中間値](../../local/evidence/ui-fidelity/UIF-07-15/wide-undo-beat-properties.txt) · [RIFFとファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-15/verification.json)

L・D。両幅を別PIDで開き、第2拍の `歌詞 A` とCycle Lyricsで選んだ `Lyric B` の文字・時刻・Timingを確認した。別起動後の3ファイルは内容・更新時刻とも最後の保存と一致した。Releaseのコンパイル・リンク、`cue_codec`、`transport_cues` を含むCTest 145件が成功した。比較中のTransport起動は0回。[別起動の歌詞 A](../../local/evidence/ui-fidelity/UIF-07-15/narrow-reopened-first-native.jpg) · [別起動のLyric B](../../local/evidence/ui-fidelity/UIF-07-15/narrow-reopened-second-native.jpg) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-15/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-15/ctest-release.log)

図37を目視し、GrooveとLyric資料は累計15/21。開始と所属の連動、歌詞の表示、Undo／Redoと別起動を受入。タイトルバー・字形・選択色の差、原版のキー操作と中間保存の生SGPは保留。次は図38で開始 `2:2:1` のまま所属を `2:2` に戻す操作を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-38-lyric-both-second-beat.jpg)
