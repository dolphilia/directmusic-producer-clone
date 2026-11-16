# SEG-05 Sequence の編集位置、カーソルキーと挿入

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900 の調査用コピー（PID 8000）を使い、長短2音入りの Project を複製した。表示は96 DPI、1280×800 px、親子最大化、画像1280×752 px。先頭の小節線は x=274、1小節96 px。拍子は4/4、1拍4グリッドで、`Grid` の切替は Ctrl+G、`None` は Ctrl+E を使った。座標は本体画像の左上が原点。大きな黒い矢印と青い光は操作ツールの表示。 [重点調査計画](focused-investigation-plan.md#2-編集位置の表示カーソルキーと挿入) · [実行記録](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/run.json) · [入力とハッシュ](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/fixture.json) · [画像と原本の対応](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/published-figures.json)

![開いた直後。第1小節に短い C5、第2小節に長い D5](figures/seg-edit-position-01-opened.jpg)

## 停止中の位置線と選択

D5 の (403, 255) を左クリックすると、D5 が赤、ピアノロールの白鍵に当たる列が淡黄色になった。赤い縦線は x=403 でルーラーからトラックの下の空白まで続いた。Status Bar の `Note 00:02.375` は選択した D5 の開始、`Offset 00:00:02.687` はクリックした時刻。時刻を揃えた C5 の空セル (403, 277) をクリックすると D5 は青に戻り、`Note` 欄が消えた。x と Offset は同じだった。離れた C5 の空セル (505, 277) では x=505、Offset 4.812秒。 [座標を読んだ画像](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/position-pixels.json) · [測定コード](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/measure-position.ps1)

ピアノロールがアクティブな画面には、縦線と音高行が交わる位置に小さな灰色の印が見える。例えば画面端からのキー移動後は x=470 近くの C5 行にあり、ルーラーをアクティブにすると縦線の同じ高さにあった印が消えた。青い既存ノートを縦線が横切る箇所では、青い塗りの上で線の部分が青緑に見える。 [画面端の直後](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/captures/66-right-onto-edge.jpg) · [ルーラーを選んだ後](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/captures/69-ruler-focus.jpg)

![D5 を選択。赤い矩形と線が表示され、Note と Offset は別々の時刻](figures/seg-edit-position-02-note-selected.jpg)
![D5 と同じ x の C5 空セルをクリック。D5 は青になり、線がその上を通る](figures/seg-edit-position-03-same-time-empty.jpg)

## 左右・上下キー

| アクティブな場所 | 最初の位置 | 右を1回、その後に左を1回 | 上下の結果 |
| --- | --- | --- | --- |
| Sequence、D5 を選択、Grid | x403・2.687秒 | x409・2.812秒 → x403・2.687秒 | x と Offset は同じ。D5 の赤い選択を保ったまま、鍵盤とノートが縦に移った |
| Sequence、C5 の空セル、Grid | x505・4.812秒 | x511・4.937秒 → x505・4.812秒 | 時刻を保ち、上で挿入音高が1半音上がった。下と上を順に押して元の音高へ戻す対照も行った |
| Sequence、D5 を選択、None | x403・2.687秒 | x403・2.688秒 → x403・2.687秒 | x と Offset は同じ。D5 の選択は続いた |
| Sequence、C5 の空セル、None | x505・4.812秒 | x505・4.813秒 → x505・4.812秒 | 上と下のあとに挿入した音高は C5。時刻は4.812秒に戻っていた |
| 小節ルーラー、Grid | x474・20.625秒 | x480・20.750秒 → x474・20.625秒 | x、Offset、ピアノロールの縦表示を維持 |
| TimeSig の時間領域、Grid | x475・20.645秒 | x481・20.770秒 → x475・20.645秒 | 黒く反転した小節範囲と時刻を維持 |

Grid の左右は1グリッド、初期倍率で6 px・125 ms。None は表示上の x が同じでも1クロックずつ進む。空セルの直接挿入は開始7,392クロックで、同じセルから右を1回押してから挿入すると7,393だった。クリックの直後に取得した UIA で旧値が残る場合があったため、表の Offset は撮影画像と後続の表示を照合して読んだ。 [個々の入力](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/input-details.jsonl) · [保存の照合](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/audit.json)

D5 の左隣 (383, 255) をクリックして右を押すと x383→389→395。縦線が青い D5 の上に進み、D5 は未選択のまま、`Note` 欄も出なかった。画面右端 (1254, 277) の Offset 20.416秒から右を押すと20.541秒。横表示が追従し、左側で最初に全体が見える小節は第10小節、線は x≈470。2回目で20.666秒、x≈476。左を1回押すと時刻は20.541秒に戻り、スクロールはそのままだった。

![D5 選択中の右キー。ノートは残り、位置線が6 px右に進む](figures/seg-edit-position-04-grid-right.jpg)
![C5 空セルから上キーを押した後。時刻線は同じで鍵盤とノートの表示が縦に動く](figures/seg-edit-position-05-empty-up.jpg)
![None で右キーを1回。位置線は同じ画素、Offset は4.813秒](figures/seg-edit-position-08-none-right.jpg)
![右キーで青い既存 D5 の上に位置線が入った直後](figures/seg-edit-position-17-line-crossing-note.jpg)
![右端から右キー1回。小節10が左側に見え、線が新しい表示内に入る](figures/seg-edit-position-18-right-scroll.jpg)
![小節ルーラーでの右キー](figures/seg-edit-position-19-ruler-right.jpg)
![TimeSig の時間領域での右キー。黒で反転した小節範囲は残る](figures/seg-edit-position-20-timesig-right.jpg)

## Insert キー、右クリック、Edit メニューの違い

右クリックはメニューが開いた時点で時刻を更新した。例えば直前の線 x511・4.937秒から、E5 の空セル (552, 233) を右クリックすると、メニューの背後で線は x552・5.791秒。メニュー内の `Insert Note` で、この点を含むグリッドの先頭に E5 が追加された。

同じ既存 D5 上の (399, 255) も、右クリックで D5 が選択され `Insert Note` が有効。選ぶと開始3,840クロックに D5 が追加され、元のD5（開始3,648、長さ959）と重なった。空セルで C5 を指定したあとに同じ D5 を左クリックして Insert キーを押した回では、同じ開始時刻に C5 が入った。挿入音高を C5 として D5 を左クリックし、上を1回押した回は C♯5。元の D5 は全回で同じ値を保った。

| 入力 | 挿入音高 | 論理開始＋オフセット | 実開始 | 長さ |
| --- | --- | ---: | ---: | ---: |
| Grid、C5 空セル (505, 277) の直後に Insert | C5 | 7296＋0 | 7296 | 191 |
| 同じ空セルから左右、下、上、上、Insert | C♯5 | 7296＋0 | 7296 | 191 |
| None、同じ空セルから左右、上、下、Insert | C5 | 7296＋96 | 7392 | 96 |
| None、同じ空セルから右、Insert | C5 | 7296＋97 | 7393 | 96 |
| Grid、別の E5 空セルを右クリック → Insert Note | E5 | 8832＋0 | 8832 | 191 |
| Grid、既存の D5 を右クリック → Insert Note | D5 | 3840＋0 | 3840 | 191 |
| Grid、既存の D5 を左クリック → Insert | C5 | 3840＋0 | 3840 | 191 |
| Grid、C5 空セル、既存の D5 を左クリック → 上 → Insert | C♯5 | 3840＋0 | 3840 | 191 |
| Grid、D5 空セル (526, 255) → Edit → Insert | D5 | 8064＋0 | 8064 | 191 |

時刻と長さはクロック。追加した9音の Velocity は100。挿入直後は新しいノートが赤になり、`Note` はその開始時刻、Offset は挿入の操作前より125 ms先を表示した。Undo で追加音は消え、保存末尾の `seqt/evtl` は元の2音と全フィールド一致した。Edit はメニュー単体画像を対象に `Insert` を選んだ回で実行できた。先行する本体画像座標からのクリックとアクセスキーを試した回は、メニューは閉じたものの音符数が増えなかった。 [挿入・Undo の SGP 照合](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/audit.json) · [復元後の SGP](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/saved/96-final-two-notes.sgp)

![C5 空セルで上キーを押してから挿入し、F11 で C♯5 を確認](figures/seg-edit-position-06-insert-properties.jpg)
![Undo 後は元の C5 と D5 の2音](figures/seg-edit-position-07-undo.jpg)
![別の E5 空セルの右クリック。背後で位置線が x552 に移る](figures/seg-edit-position-09-context-empty.jpg)
![E5 の右クリック位置に挿入し、線が右へ進んだ直後](figures/seg-edit-position-10-context-inserted.jpg)
![既存 D5 上のコンテキストメニュー。Insert Note が有効](figures/seg-edit-position-11-context-on-note.jpg)
![メニューで追加した短い D5 が長い D5 と重なる](figures/seg-edit-position-12-overlap.jpg)
![同じ D5 上で Insert キーを押した回。短い C5 が下の行に入る](figures/seg-edit-position-13-key-on-note.jpg)
![既存 D5 を選択後に上キーを押した回。追加音は C♯5](figures/seg-edit-position-14-key-up-on-note.jpg)
![本体の Edit メニューにある Insert](figures/seg-edit-position-15-main-edit.jpg)
![D5 の空セルを選んだ後、Edit の Insert で追加した D5](figures/seg-edit-position-16-main-edit-inserted.jpg)

## 再生時との違い

TimeSig にフォーカスがある停止中の Offset 20.645秒から、Transport の `Play From Start` を実行すると先頭側に戻った。停止ボタンが表示され、撮影画像では赤い線が x=357、`Elapsed 1.731` 秒、`Offset 1.731` 秒。その後 Stop Immediate を押し、緑の再生ボタンが戻った。停止直後は x=606、Offset 6.910秒。再生中と停止中で縦線の形は共通で、停止ボタンと Elapsed の進行が再生中の手がかりになる。終了時に挿入を取り消し、元の2音と Grid に復帰した。 [最終画面](../../../work/original-gui/SEG-05-edit-position-insert/20261116T0710482142986Z/captures/96-final-two-notes.jpg)

![先頭から再生中。停止ボタンが表示され、Elapsed と Offset が進む](figures/seg-edit-position-21-playback.jpg)
![即時停止後。緑の再生ボタンと停止した位置線](figures/seg-edit-position-22-stopped.jpg)

## DenseStrips での Insert 単独入力

2026-11-16。原版の独立したコピーで `DenseStrips.sgp` を開き、Guide の C5 の空セル (502, 328) をクリックした。Insert キーを単独で送り、保存した SGP の Sequence 60件に、開始2112クロック、長さ191クロック、Velocity 100 の C5 が1件加わったことを確認した。Undo 後に保存した SGP の Sequence イベントは、元の60件と全フィールドが一致した。 [挿入した SGP](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/saved/insert.sgp) · [Undo 後の画像](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/captures/21-insert-undo.jpg) · [Undo 後の SGP](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/saved/undo.sgp) · [保存値の照合](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/audit.json)

![DenseStrips の C5 空セルに Insert キーで追加したノート](figures/seg-edit-position-23-direct-insert-dense-strips.jpg)
