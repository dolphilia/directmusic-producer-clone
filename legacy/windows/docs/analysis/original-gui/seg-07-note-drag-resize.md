# SEG-07　ピアノロールのノート移動・伸縮と所属拍

[調査計画](README.md) · [ノートの初回検証](seg-07-note-gestures.md) · [選択と混在値](seg-05-selection.md) · [実行記録](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/run.json) · [画像対応表](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/published-figures.json) · [SGP の保存値](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示して親・子ウィンドウを最大化。全景は1280×752 px、Sequence Properties は391×200 px。座標の原点は対象画像の左上。青い光と黒い矢印は操作ツールの表示。その近くに重なる矢印は原版ウィンドウのポインター。

前回の `after-gestures.sgp` を固定入力にした。1本の Sequence と4/4の TimeSig がある。横倍率0.048828125 px/クロック、小節幅150 px、1グリッドは192クロックで9.375 px。初期の長い D5 の矩形は x=452〜499、y=263〜272 付近。先頭の短い C5 は192クロックから長さ191、D5 は3,648クロックから長さ959。音高の画面表示は C5／D5、保存上の MIDI 番号は60／62、Velocity は両方100。 [固定入力](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/inputs/Project2/Segment1.sgp) · [元の記録](seg-07-note-gestures.md)

![専用コピーの先頭。4/4、C5、長い D5、下端に No CC Tracks](figures/seg-note-drag-01-baseline.jpg)

## 解放後のポインターと、ノート外までのドラッグ

ピアノロールを選び、Ctrl+G で `Snap To > Grid`。D5 を左クリックして離すと、青い矩形が赤くなり、行に淡黄色の白鍵側の帯が出る。Status Bar は `Note 00:02.375`。赤い現在位置線と Offset はクリック位置に追従する。中央 (475, 268) では四方向矢印、右端 (498, 268) と左端 (453, 268) では水平の両矢印。中央の F11 は `Sequence Properties`。Start は `2・1・4・0`、End は `2・3・1・-1`、Duration は `0・1・1・-1`。

| Snap | 始点 → 終点 | 解放時の選択 | 保存した開始／長さ（クロック） |
| --- | --- | --- | --- |
| Grid | (475, 268) → (539, 268) | 青 | 3,648／959 |
| Grid | (498, 268) → (535, 268) | 青 | 3,648／959 |
| Grid | (453, 268) → (415, 268) | 赤 | 3,648／959 |
| None | (475, 268) → (1118, 244) | 青 | 3,648／959 |

None は Ctrl+E で選んだ。右クリックの `Snap To` サブメニューには None、Grid、Beat、Barline が並び、ショートカットは Ctrl+E、Ctrl+G、Ctrl+T、Ctrl+B。長い斜めドラッグ中に3回の撮影を要求した。最初の2回の要求はドラッグ完了前に出したが、戻った3枚には右側の終点と解放後の青いノートが写っていた。押したままのプレビューと、ノート外までのドラッグが処理される条件は追試に残る。 [斜め操作の記録と取得時刻](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/captures/022-none-long-diagonal-probe.json) · [保存値](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/audit.json)

![D5 の中央をクリックして解放。赤い選択と四方向矢印](figures/seg-note-drag-02-center-cursor.jpg)

![D5 の Properties。Start 2・1・4・0、Velocity 100](figures/seg-note-drag-03-baseline-properties.jpg)

![中央から外へ横にドラッグした後。青い D5 の位置・長さは同じ](figures/seg-note-drag-04-grid-long-center.jpg)

![右端でクリックを離すと水平の両矢印](figures/seg-note-drag-05-right-cursor.jpg)

![右端からノートの外までドラッグした後](figures/seg-note-drag-06-grid-right-outside.jpg)

![左端でクリックを離すと水平の両矢印](figures/seg-note-drag-07-left-cursor.jpg)

![左端から外へドラッグした後。D5 は赤の選択が残る](figures/seg-note-drag-08-grid-left-outside.jpg)

![Snap To の None にチェック。4項目とショートカット](figures/seg-note-drag-09-none-menu.jpg)

![None で長く斜めにドラッグした後。D5 は元の行・位置](figures/seg-note-drag-10-none-diagonal.jpg)

## 同じノート上で解放すると値が変わった試行

None で D5 をあらかじめ選び、y=268 のまま短いドラッグを3回実行。各回 Ctrl+S で保存し、次の回は直前の編集結果を使った。最初の解放位置は当初の右端寄り。2回目の始点 x=498 は延長済みノートの内側。3回目の始点 x=453 は移動済みノートの内側で、終点 x=478 はその右端寄りだった。いずれも操作前のクリック後に見える原版カーソルは四方向矢印だった。

| 操作 | x の始点 → 終点 | 開始 | 長さ | 終了 | 矩形の変化 |
| --- | --- | ---: | ---: | ---: | --- |
| 固定入力 | — | 3,648 | 959 | 4,607 | — |
| [1](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/026-save-none-center-short.sgp) | 475 → 489 | 3,648 | 1,246 | 4,894 | 右端が約14 px 右へ |
| [2](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/029-save-none-right.sgp) | 498 → 472 | 3,115 | 1,246 | 4,361 | 全体が約26 px 左へ |
| [3](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/032-save-none-left.sgp) | 453 → 478 | 3,115 | 1,758 | 4,873 | 右端が約25 px 右へ |

開始は論理時刻＋オフセット、終了は開始＋長さ。値はクロック。3回の比較では、直前に表示されたポインターの形が同じでも、開始時刻が変わる試行と長さが変わる試行があった。始点でのポインター、解放位置、ノートの矩形と保存された時刻を個別に記録した。ドラッグ中に編集の種類が決まる時点は未確認。

![短い None の試行前。x=475 の四方向矢印と長さ959の D5](figures/seg-note-drag-11-none-short-before.jpg)

![x=489 で解放。左端を維持して右側に14 px ほど伸びる](figures/seg-note-drag-12-none-short-after.jpg)

![伸びたノートの x=498。四方向矢印](figures/seg-note-drag-13-none-move-before.jpg)

![x=472 で解放。ノート全体が左へ移動](figures/seg-note-drag-14-none-move-after.jpg)

![移動済みノートの x=453。四方向矢印](figures/seg-note-drag-15-none-next-resize-before.jpg)

![x=478 で解放。移動済みの左端のまま右端が伸びる](figures/seg-note-drag-16-none-next-resize-after.jpg)

![3回後の D5。Start 2・1・1・43、Duration 0・2・1・30](figures/seg-note-drag-17-none-result-properties.jpg)

### Undo

3回目のあと、D5 の Properties を開閉して Edit メニューを表示した。そこには `Undo Change Sequence`。メニューを Esc で閉じ、Ctrl+Z のたびに画面と保存値を確認した。1回目の保存は3回目のドラッグの結果と同じ開始・長さ。2回目で最後の右端延長が戻り、3回目で移動が戻り、4回目で入力の長さに戻った。この最初の1回の履歴ができた操作は未特定。後の単独の Grid 移動では1回の Ctrl+Z、Ctrl+Y で前後の矩形を行き来できた。 [Undo 各段階の保存値](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/audit.json) · [入力と同じノートに戻した SGP](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/045-save-back-to-input.sgp)

![Edit メニューの Undo Change Sequence](figures/seg-note-drag-18-undo-menu.jpg)

![最初の Ctrl+Z の直後。ノートの開始と幅は同じ](figures/seg-note-drag-19-undo-first-key.jpg)

![2回目の Ctrl+Z で右側の延長が戻る](figures/seg-note-drag-20-undo-second-key.jpg)

![3回目の Ctrl+Z でノートの平行移動が戻る](figures/seg-note-drag-21-undo-third-key.jpg)

![4回目の Ctrl+Z で最初の長さ959へ戻る](figures/seg-note-drag-22-undo-to-input.jpg)

## 同じ座標で Grid と None を比較

矩形を入力時の位置・長さに戻し、右クリックの Snap To で Grid のチェックを確認。None の最初と同じ (475, 268) → (489, 268) を試すと、開始は3,648、長さは1,246。None と同じ長さの増分287クロックだった。 [Grid での右端延長](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/053-save-grid-short.sgp) · [None での右端延長](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/026-save-none-center-short.sgp)

![Snap To の Grid にチェック](figures/seg-note-drag-23-grid-menu.jpg)

![元の長さに戻した Grid の D5。None と同じ始点](figures/seg-note-drag-24-grid-short-before.jpg)

![Grid でも x=489 で解放すると右端が伸びる](figures/seg-note-drag-25-grid-short-after.jpg)

次の比較は、開始3,648、長さ1,246の D5 を各試行の開始状態にした。開始時の矩形は x=452〜512 付近。y=268 を共通にし、左へ9 px の操作を x=475 と x=488 の2通りから実行。右端を縮める対照では x=511 で水平矢印を確認し、x=505 で解放した。

| 使用した x と Snap | 保存した開始 | 長さ | 終了 | 矩形の変化 |
| --- | ---: | ---: | ---: | --- |
| [475 → 466・Grid](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/059-save-grid-move.sgp) | 3,456 | 1,438 | 4,894 | 右端を維持し左端が192クロック早まる |
| [475 → 466・None](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/065-save-none-move.sgp) | 3,464 | 1,430 | 4,894 | 右端を維持し左端が184クロック早まる |
| [488 → 479・Grid](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/080-save-grid-translation.sgp) | 3,456 | 1,246 | 4,702 | 全体が192クロック早まる |
| [488 → 479・None](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/070-save-none-translation.sgp) | 3,463 | 1,246 | 4,709 | 全体が185クロック早まる |
| [511 → 505・None](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/074-save-none-right-shortening.sgp) | 3,648 | 1,123 | 4,771 | 左端を維持して長さが123クロック減る |

どちらの Snap でも、左端だけの移動とノート全体の移動を別々に再現できた。Grid ではどちらの操作も左端が1グリッド（192クロック）動いた。None は左右の実際のピクセル差に近いクロック差だった。両方の中央移動、および左右の伸縮で D5 の MIDI 番号、Velocity、PChannel を保存値で確認した。最後の Grid の全体移動を Undo して元の位置を表示し、Ctrl+Y すると開始3,456の編集結果が復元された。 [Redo の SGP](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/083-save-redo-translation-grid.sgp)

![長さ1246の D5 で左方向への短い操作を始める](figures/seg-note-drag-26-grid-left-stretch-before.jpg)

![Grid で x=466 へ。右端を維持して左端が1グリッド早まる](figures/seg-note-drag-27-grid-left-stretch-after.jpg)

![同じ長さ1246・同じ始点の None の状態](figures/seg-note-drag-28-none-left-stretch-before.jpg)

![None で x=466 へ。右端を維持して左に伸びる](figures/seg-note-drag-29-none-left-stretch-after.jpg)

![長さ1246の中央寄り x=488 で四方向矢印](figures/seg-note-drag-30-none-translation-before.jpg)

![None で x=479 にドロップ後。長さを維持した左移動](figures/seg-note-drag-31-none-translation-after.jpg)

![長さ1246の右端近く x=511 の水平矢印](figures/seg-note-drag-32-right-shorten-before.jpg)

![None で x=505 にドロップ。左端を維持して短縮](figures/seg-note-drag-33-right-shorten-after.jpg)

![短縮を Undo。Grid で中央寄り x=488 を選択](figures/seg-note-drag-34-grid-translation-before.jpg)

![Grid で x=479 へ。ノート全体が1グリッド左へ](figures/seg-note-drag-35-grid-translation-after.jpg)

![Grid の平行移動を Ctrl+Z。矩形は前の位置](figures/seg-note-drag-36-undo-controlled-move.jpg)

![Ctrl+Y で平行移動を復元](figures/seg-note-drag-37-redo-controlled-move.jpg)

## Sequence Properties の所属拍と物理開始

Grid で左へ移動した D5 を選び F11。Start は `2・1・3・0`、End は `2・3・1・94`、Duration は `0・1・2・94`。下端の `Belongs to Beat` は上の数ピクセルが見え、Bar・Beat の2欄が並ぶ。アクセシビリティ値は `1・4`。

Duration の Tick 欄をクリックして Tab を押すと、下端の Belongs to Beat の Bar（ID 250）にフォーカスが移る。Home、Shift+End で選択し `2`、Tab。次の Beat（ID 247）に `1`、Tab。最後は Sequence タブ見出しに戻った。変更後の所属拍は `2・1`。ノートの開始位置に相当する Start Time と矩形の横位置は保たれ、保存データの論理時刻とオフセットの内訳が変わった。 [変更前の欄](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/captures/085-moved-note-properties-a11y.json) · [変更後の欄](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/captures/089-belongs-beat1-a11y.json)

| 状態 | Belongs to Beat | 論理時刻 | オフセット | 開始 | 長さ |
| --- | --- | ---: | ---: | ---: | ---: |
| [Grid 移動後](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/083-save-redo-translation-grid.sgp) | 1・4 | 2,880 | 576 | 3,456 | 1,246 |
| [所属拍を編集](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/091-save-belongs-changed.sgp) | 2・1 | 3,072 | 384 | 3,456 | 1,246 |

![Grid 移動後の Properties。Start 2・1・3・0、Duration 0・1・2・94](figures/seg-note-drag-38-translated-properties.jpg)

![Duration の Tick から Tab。下端の Belongs to Beat に移る](figures/seg-note-drag-39-belongs-tab-focus.jpg)

![Bar を2に確定して Beat に移る](figures/seg-note-drag-40-belongs-bar-changed.jpg)

![Beat を1に確定すると Sequence タブに戻る](figures/seg-note-drag-41-belongs-beat-changed.jpg)

![所属拍の変更後。ノート矩形の時刻と幅は変わらない](figures/seg-note-drag-42-belongs-edit-result.jpg)

### 音高を1半音変え、別プロセスで復元

同じノートの Properties を再度開き、MIDI Note の音名側の上スピンを1回押した。D から D#、オクターブは5。ノートは約12 px 上の隣の行に移動した。保存された MIDI 番号は62から63。開始3,456、長さ1,246、Velocity 100。 [音高変更後の SGP](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/saved/096-save-note-pitch.sgp)

Project を閉じて Producer を通常終了し、Producer が0プロセスの状態から同じ EXE を起動した。別コピーから開き直すと、D#5 の矩形と横位置、Start `2・1・3・0`、Duration `0・1・2・94`、Belongs to Beat `2・1` が確認できた。再読込用 SGP の SHA-256 は保存時点と一致する。 [再読込用 SGP](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/reopen/Project2/Segment1.sgp) · [再読込時の欄](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/captures/101-reopened-properties-a11y.json)

![MIDI Note の上スピンで D#5](figures/seg-note-drag-43-pitch-edit-properties.jpg)

![D#5 が D5 の1行上に表示される](figures/seg-note-drag-44-pitch-edit-result.jpg)

![別プロセスで開き直したピアノロール](figures/seg-note-drag-45-reopened-piano.jpg)

![D#5、Start 2・1・3・0、Duration 0・1・2・94 を再確認](figures/seg-note-drag-46-reopened-properties.jpg)

## 終了時と残る検証

Project を閉じ、View のチェック4項目を確認。Producer は応答する1プロセス。別の専用コピーで Beat・Barline を含む4方式の挿入と移動、表示端、時刻ゼロの境界を照合した。押下中の描画とポインター、上下ドラッグでの音高変更、オートスクロールの発火条件、修飾キーによる複製は追試対象。 [Snap の4方式と表示端](seg-07-note-snap-viewport.md) · [実行記録](../../../work/original-gui/SEG-07-note-drag-resize/20261115T061752273Z/run.json) · [調査計画](README.md)

![終了時の View。チェック4項目](figures/seg-note-drag-47-final-view.jpg)

![Project を閉じた最後の画面](figures/seg-note-drag-48-final-idle.jpg)
