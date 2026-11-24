# UIF-06-99 Style1から生成したChord TrackのUndo／Redo

## 原版と比較入力

O。図44ではUndoでChords行が消え、Signpostsの次にStylesとBandsが並ぶ。図46ではRedoでSignpostsとStylesの間にChords行と第2小節第1拍の `2CM` が戻る。両図でFの濃い選択帯はなく、Signpostsの背景は通常色。赤い位置線、 `Chordmap1`、 `Style1`、 `121.00`、 `Band1` は同じ。本文はUndo後のSGPが生成前と全バイト一致したと記録する。図44・46を個別に目視し、本文と両図のSHA-256が調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致することを確認した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#style-を使った場合) · [図44](../../legacy/windows/docs/analysis/original-gui/figures/compose-44-undo-style.jpg) · [図46](../../legacy/windows/docs/analysis/original-gui/figures/compose-46-redo-style.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-99/reference.sha256)

L。UIF-06-97の幅別Project2を複製した。Segment2はChord TrackとPattern Trackを持たず、第2小節にF・Cadenceオフがある。macOS 15.6.1のReleaseで、実行ファイルの署名領域を除いた内容はUIF-06-98と同じだった。1280／900 pt、Retina 2×、子窓最大化で確認した。[生成前の比較入力](ui-fidelity-uif-06-97-2026-11-16.md#保存値と判定) · [入力のハッシュ](../../local/evidence/ui-fidelity/UIF-06-99/input-state.json)

## 生成と履歴の操作

L。両幅で第2小節のFを選び、Compose Chordsを実行した。Segmentを保存した後、Editメニューに `Undo Compose Chords` が表示された。TimelineにフォーカスしてCtrl+Zを押すとChords行ごと消え、Signpostsの次はStylesに戻った。Editメニューの `Redo Compose Chords` を確認し、同じTimelineでCtrl+Yを押すとChords行と `2CM` が復元された。生成直後に残ったSignposts行の淡い黄色はUndoで通常色に戻り、Redo後も通常色だった。濃いセル選択は戻らず、位置表示は `2:1:208`、F、Chordmap1、Style1、Tempo 121.00、Band1を保持した。[UndoとRedoの画面比較](../../local/evidence/ui-fidelity/UIF-06-99/history-comparison.png) · [通常幅のUndoメニュー](../../local/evidence/ui-fidelity/UIF-06-99/wide-undo-menu.txt) · [狭幅のRedoメニュー](../../local/evidence/ui-fidelity/UIF-06-99/narrow-redo-menu.txt)

## 保存値と判定

L。生成、Undo、Redoの各状態で⌘Sを押して保存した。Undo後の2076バイトは生成前と全バイト一致し、Redo後の2292バイトは今回の初回生成後およびUIF-06-98の生成版と全バイト一致した。独立したRIFF読取で、Undo後は既存6トラックだけ、Redo後はGroup 1のChord Trackが1本増え、3072 clocks・名前M・4つのroot 12の1件があることを確認した。F・CadenceオフとChordMapのKey、Style1、Tempo、Band1を保持。原版のStyleのRedo後には `trkx` が1件増え、コードレコードの名前の終端より後ろに差があったという。Macの生成後とRedo後のChord Trackはどちらも `trkh` と `cord` で構成され、コードレコードを含めて一致した。原版の生SGPと差分JSONは作業ツリーと調査コミットから入手できず、原版の差は本文の記録に基づく。[原版の保存データの記述](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#保存データの照合) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-99/verification.json)

L。Redo後のProjectと、保存したUndo版SGPを入れた比較コピーを幅別の別プロセスで開いた。Undo版はChords行がなく、Redo版は `2CM` を復元した。狭幅のRedo版でChord Propertiesの `2C` と `M` を確認した。4コピーすべてで別起動前後の各5ファイルの全バイトと更新時刻が一致した。Release CTestは `chord_map_compose` と `segment_composition` を含む145件が成功した。[通常幅のUndo版](../../local/evidence/ui-fidelity/UIF-06-99/wide-undo-reopened-crop.png) · [狭幅のRedo版](../../local/evidence/ui-fidelity/UIF-06-99/narrow-redo-reopened-crop.png) · [Chord Properties](../../local/evidence/ui-fidelity/UIF-06-99/narrow-redo-properties.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-99/ctest-release.log)

図44・46を目視し、この文書の掲載図は17／17枚。既存実装で行単位のUndo／Redo、選択の解除、保存値、別起動を受入。原版の `trkx` の内容とコードレコードの直接照合、外観の細部、実音は保留。次は続編のChordMapでC1の作成とルート変更を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [通常幅のRedo版Project](../../local/evidence/ui-fidelity/UIF-06-99/wide/Project2.pro) · [狭幅のRedo版Project](../../local/evidence/ui-fidelity/UIF-06-99/narrow/Project2.pro)
