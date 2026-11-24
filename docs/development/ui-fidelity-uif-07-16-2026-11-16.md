# UIF-07-16 開始を保って所属を第2拍に戻す

## 原版と比較入力

O。図38を目視した。391×200 pxのLyric Propertiesに `Lyric B`、Start TimeのBar 2・Beat 2・Tick 1、Belongs ToのBar 2・Beat 2が見える。所属Beatの `2` が選択状態で、ポインターはスピン付近。本文には、開始を `2:2:1` に維持してBelongs ToのBeatを1上げたとある。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#start-time-と-belongs-to同じ拍の切り替え) · [図38](../../legacy/windows/docs/analysis/original-gui/figures/evt-38-lyric-both-second-beat.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-16/original.sha256)

L。UIF-07-15の保存版を1280／900 ptの比較用コピーに使用した。macOS 15.6.1、Retina 2×、再生停止時に第2拍を選択した。F11では先行する `歌詞 A` が開き、Cycle Lyricsで選んだ `Lyric B` の開始は `2:2:1`、所属は `2:1`、At Time Stampだった。比較用ReleaseはUIF-07-15の実行ファイルと全バイト一致した。[前ケースの保存値](ui-fidelity-uif-07-15-2026-11-16.md#保存別起動と判定) · [先行の歌詞](../../local/evidence/ui-fidelity/UIF-07-16/wide-initial-first.txt) · [変更前のLyric B](../../local/evidence/ui-fidelity/UIF-07-16/wide-initial-second.txt)

## 所属拍とフォーカス

L。1280 ptではBelongs To Beatの上スピン、900 ptでは同じ欄にフォーカスして↑を押した。両幅とも391×200 ptの窓で所属が `2:2` になり、所属Beatの `2` が選択された。開始 `2:2:1`、At Time Stamp、歌詞欄の表示を維持した。[1280 ptのスピン操作後](../../local/evidence/ui-fidelity/UIF-07-16/wide-changed.jpg) · [900 ptのキー操作後](../../local/evidence/ui-fidelity/UIF-07-16/narrow-changed.jpg)

L。1280 ptは閉じるボタン、900 ptはCmd＋Wで閉じるとTimelineにフォーカスが戻った。編集カーソルは比較時のクリック位置 `2:2:420`、Offset `00:00:02.773` に残った。クリックを挟まずF11を押して `Lyric B` と変更後の所属を再確認した。[閉じた直後](../../local/evidence/ui-fidelity/UIF-07-16/narrow-closed.txt) · [そのままF11で開いた値](../../local/evidence/ui-fidelity/UIF-07-16/narrow-held.txt)

## 保存・別起動と判定

L・D。Undoで所属 `2:1`、Redoで `2:2` を確認し、各段階を保存した。UndoのSegment1.sgpは比較入力と全バイト一致し、Redoは初回保存と一致した。所属変更の差は `Lyric B` の `lyrh` の1バイト（16進の `0c`→`0f`）。開始3841 clocksを保持し、所属は3072から3840 clocksに変わった。Group 1の `歌詞 A` のレコード、他の9トラック、Segment2の内容と更新時刻を保持した。PROの差はSegment1参照の更新時刻のみだった。[Undo後の値](../../local/evidence/ui-fidelity/UIF-07-16/wide-undo-second.txt) · [Redo後の値](../../local/evidence/ui-fidelity/UIF-07-16/wide-redo-second.txt) · [RIFFとファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-16/verification.json)

L・D。両幅を別PIDで開き、同じ拍から `歌詞 A` と `Lyric B` を個別に選び、両方の開始・所属・Timingを確認した。別起動後の3ファイルは内容・更新時刻とも最後の保存と一致した。現行Releaseの機械語は比較用Releaseと一致し、`cue_codec`、`transport_cues` を含むCTest 145件が成功した。比較中のTransport起動は0回。[別起動の歌詞 A](../../local/evidence/ui-fidelity/UIF-07-16/narrow-reopened-first.txt) · [別起動のLyric B](../../local/evidence/ui-fidelity/UIF-07-16/narrow-reopened-native.jpg) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-16/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-16/ctest-release.log)

図38を目視し、GrooveとLyric資料は累計16/21。所属の変更、フォーカス、Undo／Redo、別起動を既存実装で受入。原版のキー順と中間保存の生SGP、タイトルバー・字形・選択色の差は保留。次は図39の同じ拍にある2件のうち選択したラベルが表示される状態を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-39-lyric-same-display-cell.jpg)
