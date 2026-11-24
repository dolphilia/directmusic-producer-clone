# UIF-06-73 ChordのFlats表示、Hide from Chord Rhythm、Undo

## 原版の資料と比較入力

O。図44では第2小節第2拍のChordが、Propertiesを閉じると拍先頭に白字の `2DbM` で表示される。黒いのはその1拍で、行の他の拍は淡黄色。図45の占有セルの右クリックでは、Insertは灰色、DeleteとHide from Chord Rhythmは有効。図46でHideを選ぶと `(2DbM)` となり、図47でCtrl+Zを押すと括弧と黒い拍選択が消える。Chordは同じ拍に残る。本文と4図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` とSHA-256が一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md#hide-from-chord-rhythm-と取り消し) · [図44](../../legacy/windows/docs/analysis/original-gui/figures/harm-44-chord-flat-label.jpg) · [図45](../../legacy/windows/docs/analysis/original-gui/figures/harm-45-chord-selected-menu.jpg) · [図46](../../legacy/windows/docs/analysis/original-gui/figures/harm-46-chord-hide-rhythm.jpg) · [図47](../../legacy/windows/docs/analysis/original-gui/figures/harm-47-chord-hide-undone.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-73/reference.sha256)

L。前ケースでChord Inversionを編集した合成Project2を複製し、macOS 15.6.1のReleaseで1280／900 pt、子窓最大化、Sequence 3行を折り畳んだ停止中のSegment1を使った。修正前はPropertiesでFlatsをオンにしても閉じるとTimelineが `2C#M` を表示し、占有セルにHide from Chord Rhythmの項目が現れなかった。[比較入力の来歴](ui-fidelity-uif-06-72-2026-11-16.md#保存別起動と判定) · [修正前のラベル](../../local/evidence/ui-fidelity/UIF-06-73/baseline-label-detail.jpg) · [修正前の右クリック](../../local/evidence/ui-fidelity/UIF-06-73/baseline-menu.txt)

## 表示、メニューと取り消し

L。Chord/Scaleと同じTimelineがFlatsを参照するようにした。表示設定はそのTimelineの編集セッション内で共有する。両幅でPropertiesを閉じ、拍先頭の白字 `2DbM`、黒い1拍、淡黄色の行を確認した。占有セルでもクリック位置にChord専用メニューを出し、Insertは灰色、DeleteとHide from Chord Rhythmは有効。Hideを選ぶと括弧付きの白字 `(2DbM)` と未保存マークが出た。Ctrl+Zで括弧と選択色が消え、未保存マークも消えた。位置は2:2:0のまま、同じセルに黒字 `2DbM` が残った。画像のセルと隣の拍の色も独立に確認した。[Flatsのラベル](../../local/evidence/ui-fidelity/UIF-06-73/wide-flat-label-detail.jpg) · [占有セルのメニュー](../../local/evidence/ui-fidelity/UIF-06-73/wide-menu-detail.jpg) · [900 ptでHide](../../local/evidence/ui-fidelity/UIF-06-73/narrow-hidden-detail.jpg) · [900 ptでUndo](../../local/evidence/ui-fidelity/UIF-06-73/narrow-undo-detail.jpg) · [Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp#L7613)

## 保存、再読込と判定

D・I。SDKの `DMUS_IO_CHORD` で確認できる `bFlags` は無音の指定で、原版のHideの保存形式は手元の資料から特定できなかった。Macの編集用として、`LIST cord` にバージョン1と非表示にするChordのtickを持つ `crrh` を加えた。対象の移動・削除と整合させ、既存の `crdb`、未知チャンク、paddingを保持する。[Microsoft SDKのDMUS_IO_CHORD](https://learn.microsoft.com/en-us/previous-versions/ms807873%28v%3Dmsdn.10%29) · [RIFFの実装](../../modules/formats/src/chord.cpp#L14)

L。両幅で再度Hideを保存し、SGPに `crrh` が1件、増えたのはヘッダー込み16バイトと親チャンクの長さの更新。3840 tickのChordの `crdb`、名前M、ネイティブフラグ、4段の転回マスク、他の8トラックとSegment2.sgpは全バイト一致した。保存後もUndoが使え、1280 ptではCtrl+Z、900 ptではEditのUndoで戻した。再保存したSegment1.sgpは両幅とも入力と全バイト一致し、Project2.proではSegment1参照の更新時刻だけが変わった。別起動で、保存したHide版には括弧とチェックが出て、Undoを保存した版では消えていた。両方で確認時にFlatsを選び直した。Release CTestは145件すべて成功した。[保存後のEditメニュー](../../local/evidence/ui-fidelity/UIF-06-73/narrow-edit-undo-entry.jpg) · [別起動のHideチェック](../../local/evidence/ui-fidelity/UIF-06-73/reopened-hidden-menu.txt) · [RIFF・画面・プロセスの照合](../../local/evidence/ui-fidelity/UIF-06-73/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-73/ctest-release.log)

図44〜47を目視し、累計14／22。Flatsの拍ラベル、Insert・Delete・Hideの有効状態、括弧表示、Undoと保存・再読込は修正して受入。Cut／Copy／Select All／Delete Track(s)の有効状態、Flatsの別起動での自動復元、Pattern選択へのHideの反映、原版生SGPとの直接比較は保留。[資料台帳](../plans/macos-original-gui-source-register.md)

D・I。UIF-06-74の関連資料の確認で、SDKが `DMUS_CHORDKEYF_SILENT` のChordをPattern選択から除外すると説明していることを確認した。原版のHideと同じ意味を持つ保存候補なので、原版の保存差分と通常の和声変換への影響を確認する際の根拠とする。[SDKのDMUS_CHORD_KEY](https://learn.microsoft.com/en-us/previous-versions/ms807493%28v%3Dmsdn.10%29)
