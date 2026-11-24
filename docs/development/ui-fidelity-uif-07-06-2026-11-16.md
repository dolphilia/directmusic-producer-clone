# UIF-07-06 Fill、Level 3、±1、Sequential from First

## 原版と比較入力

O。図19を目視した。391×200 pxのGroove Level Propertiesで、左のFillが青地に白字。右の数値欄はLevel 3と±1で、各欄に上下のスピンがあり、Noneチェックはオフ。閉じたRepeat Pattern欄は `Sequential from First` に青い選択と点線が出ている。原版の保存記録には3072 clocks、コマンド1、レベル3、範囲2、繰り返し2の1件がある。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#groove-level-と繰り返し) · [図19](../../legacy/windows/docs/analysis/original-gui/figures/evt-19-groove-sequential.jpg) · [原版の保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#保存別起動での照合) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-06/original.sha256)

L。UIF-07-05のNone、Level 1、±0、Randomを持つProject2を幅別に複製した。macOS 15.6.1、Retina 2×のReleaseで第2小節のGroovesを選び、F11で開いた。変更前もスピンとRepeat PatternのReturnで4値を確定でき、Repeat Patternにフォーカスが戻った。Fill行と閉じたRepeat Pattern欄は図19より濃い青だった。変更前の比較コピーでは5回のUndoで未保存印が消え、3ファイルの内容と更新時刻は入力と一致した。[比較入力の記録](ui-fidelity-uif-07-05-2026-11-16.md#一覧とフォーカス) · [変更前の確定画面](../../local/evidence/ui-fidelity/UIF-07-06/baseline-configured-direct.jpg) · [変更前のUndo](../../local/evidence/ui-fidelity/UIF-07-06/baseline-undone.txt)

## 選択表示と確定

I・L。GrooveのEmbellishment選択と、フォーカスのあるRepeat Patternの値に同じ青 `#0078d7` を適用した。図18で採用した一覧の選択色に合わせた。Repeat Patternの白字と点線は既存のコンボ描画を使った。[Grooveページの設定](../../apps/desktop/src/editors/ProducerProperties.cpp#L4101) · [フォーカス時のコンボ描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L146) · [900 ptの確定画面](../../local/evidence/ui-fidelity/UIF-07-06/narrow-configured-direct.jpg)

L。両幅でFillを選択した。1280 ptではLevelの上スピン2回と±の上スピン1回で3と1にし、Repeat Patternを↓2回とReturnで確定した。900 ptではLevel欄へ `3` を貼り付けてReturnで確定し、±欄で↑を押して1にした。Repeat Patternは一覧の3行目をクリックした。Computer Useの最初の数字キー送出は入力欄に数字が入らず、空欄が検証で弾かれた。両幅で確定後にRepeat Patternがフォーカスを持ち、Cmd＋WでTimelineの `2:1:0` に戻った。[1280 ptのスピン操作](../../local/evidence/ui-fidelity/UIF-07-06/wide-level-range.txt) · [1280 ptの確定後](../../local/evidence/ui-fidelity/UIF-07-06/wide-configured.txt) · [900 ptのLevel確定](../../local/evidence/ui-fidelity/UIF-07-06/narrow-level-committed.txt) · [900 ptの確定後](../../local/evidence/ui-fidelity/UIF-07-06/narrow-configured.txt)

## 保存、Undo／Redo、別起動

L・D。最初のUndoで繰り返しだけがRandomに戻った。残りのUndoでNone・Level 1・±0の初期値へ戻り、保存したSegment1.sgpは比較入力と全バイト一致。Redoは1280 ptで5回、900 ptで4回行い、両幅で4値を復元した。Redo後に保存したSegment1.sgpは、両幅とも1430バイトで最初の確定保存と全バイト一致した。別PIDで起動し、同じ小節を選んでF11を押すと4値が戻った。[繰り返しのUndo](../../local/evidence/ui-fidelity/UIF-07-06/wide-undo-repeat.txt) · [全Undo後](../../local/evidence/ui-fidelity/UIF-07-06/narrow-undo-properties.txt) · [Redo後](../../local/evidence/ui-fidelity/UIF-07-06/narrow-redo-properties.txt) · [1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-06/wide-reopened-properties.txt) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-06/narrow-reopened-properties.txt)

D・L。`cmnd` のGroup 1、3072 clocksの1件を独立に読み、コマンド1、Level 3、範囲2、繰り返し2を確認した。Segment1の差はこの4バイト。PROの差はSegment1参照の更新時刻だけで、Segment2の内容と更新時刻は入力と一致した。Releaseビルドと `command_codec`、`transport_cues` を含むCTest 145件が成功した。[画面と保存値の独立照合](../../local/evidence/ui-fidelity/UIF-07-06/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-06/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-06/ctest-release.log)

図19を目視し、GrooveとLyric資料は累計6/21。4値の確定、青い選択、フォーカス、Undo／Redo、別起動を照合して受入。数字キーの直接入力、原版のキー順、タイトルバーと字形の差は保留。次は図20で閉じた後の `Fill (2-4) [Seq]` の位置と小節の選択範囲を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-20-groove-label.jpg)
