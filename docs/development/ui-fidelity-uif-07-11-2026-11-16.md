# UIF-07-11 Lyric入力とBefore Time Stamp

## 原版と比較入力

O。図27を目視した。391×200 pxのLyric Propertiesで入力欄に `歌詞 A`、Start TimeにBar 2・Beat 2・Tick 0、Belongs ToにBar 2・Beat 2が見える。Before Time Stampが選択されてフォーカス枠があり、At Time Stampは下端にかかる。本文には `Empty` のダブルクリックから入力し、Before Time Stampを選んで窓を閉じた操作がある。原版の保存記録にある1件目の開始・所属は3840 clocks、Timingは8。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の入力記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#lyric-の入力と表示) · [図27](../../legacy/windows/docs/analysis/original-gui/figures/evt-27-lyric-before-timestamp.jpg) · [原版の保存記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#保存別起動での照合) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-11/original.sha256)

L。UIF-07-10の保存版を両幅へ複製した。比較用Releaseの実行ファイルはUIF-07-10の候補と全バイト一致した。1280／900 ptとも第2小節第2拍を選んでF11を押し、`Empty` とAt Time Stampを確認した。[前ケースの保存値](ui-fidelity-uif-07-10-2026-11-16.md#保存別起動と判定) · [1280 ptの初期状態](../../local/evidence/ui-fidelity/UIF-07-11/wide-empty.txt) · [900 ptの初期状態](../../local/evidence/ui-fidelity/UIF-07-11/narrow-empty.txt)

## 入力・選択・フォーカス

L。両幅で `Empty` をダブルクリックし、歌詞欄にフォーカスを移して `歌詞 A` をペーストした。1280 ptではそのままBefore Time Stampをクリックして歌詞も確定し、900 ptではReturnで歌詞を確定してから同じラジオをクリックした。391×200 ptの窓に文字列と2:2:0／2:2が表示され、Before Time Stampだけがオンになってフォーカス枠が移った。[1280 ptの選択直後](../../local/evidence/ui-fidelity/UIF-07-11/wide-before-timestamp.jpg) · [900 ptのReturn後](../../local/evidence/ui-fidelity/UIF-07-11/narrow-text-return.txt) · [900 ptの選択直後](../../local/evidence/ui-fidelity/UIF-07-11/narrow-before-timestamp.jpg)

L。1280 ptは閉じるボタン、900 ptはCmd＋Wで閉じた。両幅ともTimelineにフォーカスが戻り、37 ptの第2拍選択と `2:2:0`（Offset `00:00:02.500`）が残った。900 ptの別起動では歌詞欄を `仮入力` に置き換えてEscを押すと `歌詞 A` に戻り、Timingと時刻を保った。閉じても未保存表示は出なかった。[1280 ptのフォーカス](../../local/evidence/ui-fidelity/UIF-07-11/wide-closed.txt) · [900 ptのフォーカス](../../local/evidence/ui-fidelity/UIF-07-11/narrow-closed.txt) · [Esc後の歌詞欄](../../local/evidence/ui-fidelity/UIF-07-11/narrow-escape-restored.txt)

## 保存・別起動と判定

L・D。各幅で最初の保存に続き、TimingのUndo、歌詞のUndo、歌詞のRedo、TimingのRedoを一段ずつ確認してSegmentとProjectを保存した。歌詞のUndo後は入力のSegment1.sgpと全バイト一致し、TimingのRedo後は初回保存と全バイト一致した。各幅を別PIDで開き直し、同じ文字列、時刻、Before Time Stampを確認した。別起動後の3ファイルは内容と更新時刻が保存直後と一致した。[TimingのUndo](../../local/evidence/ui-fidelity/UIF-07-11/wide-undo-timing-properties.txt) · [歌詞のUndo](../../local/evidence/ui-fidelity/UIF-07-11/wide-undo-text-properties.txt) · [1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-11/wide-reopened-properties.txt) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-11/narrow-reopened-properties.txt)

L・D。Group 1の `lyrt` は1件で開始・所属は3840 clocks、Timingは8。終端を含む `lyrn` のUTF-16LEは `4c6b5e8a200041000000`。対象トラックのヘッダー、既存9トラック、Segment2を保持し、PROの差はSegment1参照のサイズと更新時刻のみだった。Releaseの機械語は比較用Releaseと一致し、`cue_codec`、`transport_cues` を含むCTest 145件が成功した。比較中のTransport起動は0回。[RIFFとファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-11/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-11/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-11/ctest-release.log)

図27を目視し、GrooveとLyric資料は累計11/21。既存実装の入力・選択と保存・別起動を受入。Macのタイトルバー・文字の大きさ・ラジオの描画と原版の字形、原版のキー操作の詳細を引き継ぐ。日本語はペーストで検証し、IMEの変換・確定は保留。次は図28のTimelineラベルを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-28-lyric-first-label.jpg)
