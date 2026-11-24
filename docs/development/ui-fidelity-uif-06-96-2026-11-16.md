# UIF-06-96 Style1を参照するSegment2でのChordMap割り当て

## 原版と比較入力

O。図33では、Segment2の第1小節の `Empty` が黒く選択され、モデルレスのChordmap Propertiesに白い候補 `Project2: Chordmap1 Major` が1行出ている。トラックは上からTempo、TimeSig、Chordmap、Signposts、Styles、Bands。 `121.00`、`4/4`、`Style1`、`Band1` が見える。本文はChordmap TrackとSignpost Trackを追加し、第1小節でInsertを押して候補を選んだと記録する。図33を目視し、本文と図のSHA-256が調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致することを確認した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#style-を使った場合) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/compose-33-map-choices.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-96/reference.sha256)

L。UIF-06-95のRedo後のProject2を幅別に複製した。Segment2には4/4、Style1参照、121.00 BPM、Band1の4トラックがあった。macOS 15.6.1のReleaseで、1280／900 pt、Retina 2×、子窓最大化の状態で試した。実行ファイルの署名領域を除いた内容は前回と一致した。[比較入力](ui-fidelity-uif-06-95-2026-11-16.md#保存値と判定) · [入力のハッシュ](../../local/evidence/ui-fidelity/UIF-06-96/input-state.json)

## 挿入、取消し、割り当て

L。両幅でAdd Track(s)からChordmap Track、Signpost Trackの順に追加し、図33と同じ6行順を確認した。第1小節のセルメニューのInsertで `Empty` とChordmap Propertiesが開いた。検証環境は物理Insertキーを送出できなかった。キーとセルメニューは同じ挿入処理を呼ぶ。プロパティ窓は391×200 ptで、空欄を開くと222×13 ptの一覧に `Project2: Chordmap1 Major` が1件出た。未選択のままEscで一覧を閉じると候補欄は空白で、閉鎖後もセルは選択された `Empty` のままだった。取消し前に保存したSGPと取消し直後のSGPは全バイトと更新時刻が一致した。[セルメニューとキーの実装](../../apps/desktop/src/editors/Timeline.cpp#L3341) · [通常幅の候補](../../local/evidence/ui-fidelity/UIF-06-96/wide-choices.jpg) · [狭幅の取消し後](../../local/evidence/ui-fidelity/UIF-06-96/narrow-canceled-crop.png)

L。通常幅は候補をクリックし、狭幅は下矢印で候補を選んでReturnで確定した。参照欄に候補名が入り、モデルレスを閉じると第1小節に白字の `Chordmap1` が表示された。Style1、Tempo 121.00、Band1も表示を保持した。メイン窓とモデルレスのタイトル枠、候補の文字と枠の細部、カーソルの時刻は原版図と差がある。[通常幅の割り当て後](../../local/evidence/ui-fidelity/UIF-06-96/wide-assigned-crop.png) · [狭幅の候補選択](../../local/evidence/ui-fidelity/UIF-06-96/narrow-highlight.txt) · [画面比較](../../local/evidence/ui-fidelity/UIF-06-96/assignment-comparison.png)

## 保存値と判定

L。Segment2とProjectを保存した。独立したRIFF読取で、第1小節の `stmp=0`、`DMRF` の参照名 `Chordmap1` と相対ファイル名 `Chordmap1.cdp`、CDPおよびPROと同じGUIDを確認した。Chordmap、SignpostのGroupは1。Signpostイベントは0件で、Chord TrackとPattern Trackはなかった。元の4トラックの全バイトは同じで、時刻0のStyle1参照のGUIDと121.00 BPM、Band1を確認した。PROの差はSegment2の保存時刻とサイズ欄だった。CDP、STP、Segment1は全バイトと更新時刻を保持した。[独立照合](../../local/evidence/ui-fidelity/UIF-06-96/verification.json)

L。幅別に別プロセスで開き直し、第1小節の `Chordmap1` と、F11で開いた参照欄の候補名を確認した。各5ファイルの全バイトと更新時刻は別起動前後で同じだった。Release CTestは `style_assignment` と `chord_map_compose` を含む145件が成功した。[通常幅の別起動](../../local/evidence/ui-fidelity/UIF-06-96/wide-reopened-crop.png) · [狭幅の参照欄](../../local/evidence/ui-fidelity/UIF-06-96/narrow-reopened-properties.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-96/ctest-release.log)

図33を目視し、資料は11／17枚。既存の実装でトラック追加、セルメニューからの挿入、候補表示、取消し、割り当てと別起動を受入。物理Insertキー、表示の細部、原版生SGPとのバイト照合は保留。次は第2小節のSignpostを挿入し、CadenceをオフにしたFを保存する。[通常幅のProject](../../local/evidence/ui-fidelity/UIF-06-96/wide/Project2.pro) · [狭幅のProject](../../local/evidence/ui-fidelity/UIF-06-96/narrow/Project2.pro) · [資料台帳](../plans/macos-original-gui-source-register.md)
