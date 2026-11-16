# SEG-09　Tempo の入力境界と同じ時刻に重なる拍子・テンポ

[調査計画](README.md) · [Tempo と Time Sig の初回検証](seg-09-tempo-timesig.md) · [複数グループの TimeSig と格子](seg-09-time-signature-groups.md) · [実行記録](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/run.json) · [画像対応表](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/published-figures.json) · [保存値の照合](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示。親と Segment 子ウィンドウは最大化。全景1280×752 px、Properties 391×200 px。座標の原点は画像左上で、黒い矢印と青い光は操作ツールの位置表示。停止中に入力、選択、ルーラーと Transport の表示を観測した。

専用 Project2 の `Segment1.sgp` は前回保存した `tempo-meter.sgp` と同じ SHA-256。Length は20小節、48,384クロック。グループは Tempo が1–32、TimeSig・Sequence 3本・Bands が1。先頭は120 BPM・4/4、4,608クロックに96.50 BPM、4,908に120 BPM、9,216から6/8。横倍率0.048828125 px/クロック、時間領域は x=274 付近から始まる。 [固定入力](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/inputs/Project2/Segment1.sgp) · [素材の照合表](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/fixture.json)

![開始時の Segment。Tempo、TimeSig、展開した Sequence と2本の CC が並ぶ](figures/seg-tempo-bounds-01-baseline.jpg)

## Tempo Properties の数値欄

Tempo 行の第2小節第3拍 (505, 147) をクリック。対象の1拍が濃紺、行が淡黄色になり、この拍の表示が白い斜体になる。F11 で浮動の Tempo Properties を表示。縦に Tempo、Measure、Beat、Tick が並び、それぞれ右端に上下スピンが付く。選択時点は `96.50・2・3・0`。

欄内をクリックし、Home、Shift+End で値全体を選び、キーボードで置き換えた。文字列 `abc` の試行では貼り付けを使用。下表の「確定」は Tab で次の項目へフォーカスを移した直後。

| 設定前の値 | 操作中 | 確定時の Tempo 欄 | 行・保存など |
| --- | --- | --- | --- |
| 96.50 | `96.567` と入力 | `96.567` | 行と Transport は `96.57`。SGP の数値は96.567 |
| 96.567 | `9999` と入力 | `1000.00` | 上限に収まり、上スピンでも1000.00。下スピンで999.00 |
| 999.00 | `0` と入力 | `1.00` | 下限に収まり、下スピンでも1.00。上スピンで2.00 |
| 2.00 | `-5` と入力 | `1.00` | 負符号と数字は入力中に表示される |
| 87.25 | `abc` を貼り付け | `87.25` | 直前の値に戻る |
| 87.25 | 上スピン、続けて下スピン | `88.00`、`87.00` | 小数部分は消える |
| 87.00 | Backspace で空欄 | `87.00` | 直前の値に戻る |

確定後も Measure・Beat・Tick は `2・3・0`。この操作列の確定は浮動窓の中で完了した。Ctrl+S の前に浮動窓を閉じて SGP をそれぞれ採取した。 [96.567](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/007-save-precision.sgp) · [上限1000](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/011-save-max.sgp) · [下限1](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/015-save-min.sgp) · [87.00](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/028-save-before-collision.sgp)

![第2小節第3拍を選択。Tempo 行が淡黄色、拍の範囲が濃紺](figures/seg-tempo-bounds-02-same-beat-select.jpg)

![初回の Tempo Properties。96.50、Measure 2、Beat 3、Tick 0](figures/seg-tempo-bounds-03-tempo-properties.jpg)

![Tempo 欄へ 96.567 を入力中](figures/seg-tempo-bounds-04-precision-typing.jpg)

![Tab 後も欄は96.567。Tempo 行と Transport は96.57](figures/seg-tempo-bounds-05-precision-commit.jpg)

![Tempo に9999を入力中](figures/seg-tempo-bounds-06-above-limit-input.jpg)

![Tab で Tempo が1000.00になる](figures/seg-tempo-bounds-07-above-limit-result.jpg)

![上スピンを押しても1000.00](figures/seg-tempo-bounds-08-at-cap-spin.jpg)

![下スピンで999.00](figures/seg-tempo-bounds-09-from-cap-spin.jpg)

![確定前の0](figures/seg-tempo-bounds-10-zero-input.jpg)

![0を Tab で確定して1.00](figures/seg-tempo-bounds-11-zero-result.jpg)

![下スピンを押しても1.00](figures/seg-tempo-bounds-12-at-min-spin.jpg)

![上スピンで2.00](figures/seg-tempo-bounds-13-from-min-spin.jpg)

![確定前の -5](figures/seg-tempo-bounds-14-negative-input.jpg)

![-5 を Tab で確定して1.00](figures/seg-tempo-bounds-15-negative-result.jpg)

![Tempo 欄に貼り付けた abc](figures/seg-tempo-bounds-16-letters-input.jpg)

![Tab 後は直前の87.25](figures/seg-tempo-bounds-17-letters-result.jpg)

![87.25 から上スピンで88.00](figures/seg-tempo-bounds-18-decimal-spin-up.jpg)

![下スピンで87.00](figures/seg-tempo-bounds-19-decimal-spin-down.jpg)

![Backspace で空欄にした状態](figures/seg-tempo-bounds-20-empty-input.jpg)

![Tab 後に87.00が戻る](figures/seg-tempo-bounds-21-empty-result.jpg)

### 別プロセスで同じ小数値を選び直す

96.567 を保存したコピーを別プロセスで開き、第2小節第3拍のイベントを選んで F11。Tempo 欄の初期表示は `96.57`。値を打ち直さず Properties を閉じて Ctrl+S した比較ファイルの BPM は96.57だった。この操作列では再保存時に小数第3位が失われた。どのフォーカス移動で内部値が変わるかは追試に残す。 [最初の保存](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/007-save-precision.sgp) · [選択・Properties 開閉後の再保存](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/126-save-precision-after-readback.sgp)

![96.567を保存した素材の再読込。欄は96.57](figures/seg-tempo-bounds-57-precision-readback.jpg)

## 同じ拍の Tick 0 に Tempo 2件を置く

1. 上記の操作で1件目が87.00（第2小節第3拍 Tick 0）。パネルを閉じ、その拍を右クリックし、`Cycle Tempos` を選ぶ。F11 で2件目の120.00、Tick 300 を確認。
2. 2件目の Tempo に111.75、Tick に0を入力し、それぞれ Tab。画面では同じ拍に引き続き1件分の斜体ラベルが出る。保存した `tetr` は4,608クロックに `87.00 → 111.75` の順で2レコードを持つ。
3. 同じ拍の右クリックで `Cycle Tempos` が引き続き有効。選ぶと行の表示は `87.00`、Transport は `111.75`。F11 では87.00の欄にも `2・3・0` が出る。
4. ルーラーへ移り、x=491 をクリックすると Offset 2.875秒、Transport 120.00。x=499 は Offset 3.000秒、Transport 111.75。x=505でも111.75。選択したラベルと停止中の現在位置に対応する Transport の表示を別々に確認できる。
5. 87.00 が表示された拍をクリックして Delete。拍内の斜体ラベルが通常の `111.75` に変わる。保存すると111.75だけが同じ位置に残る。Ctrl+Z で2件が元のクロック・順番に戻る。

[同時刻の2件](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/035-save-colliding-tempos.sgp) · [削除後](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/047-save-after-tempo-delete.sgp) · [Undo 後](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/049-save-after-tempo-undo.sgp)

![異なる Tick の2件がある拍の Cycle Tempos](figures/seg-tempo-bounds-22-cycle-menu-pre.jpg)

![もう1件の Tempo。120.00、Measure 2、Beat 3、Tick 300](figures/seg-tempo-bounds-23-second-before.jpg)

![2件目を111.75に変更し Tick 0 を入力](figures/seg-tempo-bounds-24-same-tick-input.jpg)

![2件目を Tick 0 に確定。行は斜体の111.75](figures/seg-tempo-bounds-25-same-tick-transition.jpg)

![完全一致の Tick でも有効な Cycle Tempos](figures/seg-tempo-bounds-26-same-tick-menu.jpg)

![Cycle 後の行は87.00、Transport は111.75](figures/seg-tempo-bounds-27-same-tick-cycle.jpg)

![87.00 も Measure 2、Beat 3、Tick 0](figures/seg-tempo-bounds-28-first-same-tick.jpg)

![前のグリッド。Offset 2.875秒で Transport 120.00](figures/seg-tempo-bounds-29-before-beat.jpg)

![境界。Offset 3.000秒で Transport 111.75](figures/seg-tempo-bounds-30-at-beat.jpg)

![境界直後も Transport 111.75](figures/seg-tempo-bounds-31-after-beat.jpg)

![Delete で選択した87.00が消え、111.75が残る](figures/seg-tempo-bounds-32-delete-one.jpg)

![Undo で同じ拍の2件が戻る](figures/seg-tempo-bounds-33-undo-tempo.jpg)

別プロセスで重複の保存を開くと、最初に選択したイベントは87.00。Cycle 後は111.75。両方とも `2・3・0`。再保存した Tempo の時刻・値・順番は元と一致した。 [別起動での再保存](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/085-save-cold-collision.sgp)

![再読込した87.00。Measure 2、Beat 3、Tick 0](figures/seg-tempo-bounds-44-reopened-first.jpg)

![再読込した111.75。Measure 2、Beat 3、Tick 0](figures/seg-tempo-bounds-45-reopened-second.jpg)

## すでに拍子がある小節へ TimeSig を移す

第4小節の6/8をクリックし、F11。Time Signature Properties の Measure に `1` を入力し、Tab。先頭から6/8、1拍3グリッドになり、太い小節線は約150 px 間隔から112.5 px 間隔へ。ルーラーの第2小節は x=423〜424 から x=386〜387 へ移り、ピアノロールと CC の小節線もそろう。先頭6/8を右クリックすると Insert は淡色、Delete は有効。Tempo にあった Cycle に相当する項目は見られない。保存した `tims` の0クロックには6/8の1レコードがある。 [拍子移動後の SGP](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/055-save-colliding-timesigs.sgp)

![第4小節の6/8、1拍3グリッド](figures/seg-tempo-bounds-34-meter-before.jpg)

![Measure 1 を入力中](figures/seg-tempo-bounds-35-meter-move-input.jpg)

![6/8を第1小節へ移動。格子と Tempo 表示位置が切り替わる](figures/seg-tempo-bounds-36-meter-moved.jpg)

![先頭の TimeSig の右クリック。Insert は灰色、Delete は有効](figures/seg-tempo-bounds-37-meter-menu.jpg)

### 拍子の移動が同じ拍の Tempo と Bands に及ぼす変化

4/4 で同じ Tick にあった2件は、第2小節第3拍のまま別々の Tick になった。上段の Tempo ラベルは x=499 付近から x=424 付近へ。F11 と Cycle で、87.00は Tick 1、111.75は Tick 2 と確認した。6/8で第2小節第3拍は 2,304 + 2 × 384 = 3,072 クロックから始まる。始めから Tick が別々だった比較用ファイルも同じ手順で第1小節へ移動した。保存結果は下表のとおり。

| 操作時点 | 第2小節第3拍の Tempo 保存値（クロック／BPM） | Band0 論理／物理クロック | Segment Length（クロック） |
| --- | --- | --- | ---: |
| 同時刻の入力 | 4,608／87.00、4,608／111.75 | 2,304／2,303 | 48,384 |
| 同時刻の入力で6/8へ | 3,073／87.00、3,074／111.75 | 1,152／1,151 | 46,080 |
| 異なる Tick の対照入力 | 4,608／87.00、4,908／120.00 | 2,304／2,303 | 48,384 |
| 異なる Tick の対照で6/8へ | 3,373／87.00、3,374／120.00 | 1,152／1,151 | 46,080 |
| 同時刻の入力で6/8へ移動後に Undo | 4,608／87.00、4,608／111.75 | 2,304／2,303 | 48,384 |

3,373と3,374は、それぞれ6/8側の第2小節第3拍の Tick 301と302に当たる。ここでは2種類の Tick 配置を比較し、他の組み合わせでの割り当て規則は追試に残した。両試行で Length は6/8の20小節分、先頭の Tempo は120.00。Band0 の時刻は変わり、パッチのレコードと3本の Sequence のノート・CC のデータは固定入力と一致した。Ctrl+Z 後の保存には先頭4/4と第4小節6/8が戻った。 [異なる Tick の対照入力](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/control-distinct-ticks/Project2/Segment1.sgp) · [対照での拍子移動後](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/098-save-distinct-retimed.sgp) · [移動の Undo 後](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/068-save-timesig-undo.sgp)

![移動後の87.00。Measure 2、Beat 3、Tick 1](figures/seg-tempo-bounds-38-tempo-retimed-first.jpg)

![移動後の111.75。Measure 2、Beat 3、Tick 2](figures/seg-tempo-bounds-39-tempo-retimed-second.jpg)

![Undo で4/4の先頭と第4小節の6/8が戻る](figures/seg-tempo-bounds-40-undo-meter.jpg)

![先に保存した異なる Tick の対照を開く](figures/seg-tempo-bounds-49-control-distinct.jpg)

![対照でも6/8を第1小節に移し、格子と Tempo 行が変わる](figures/seg-tempo-bounds-50-control-meter-move.jpg)

拍子移動後の保存を別プロセスで開くと、第1小節の6/8、Tempo 87.00の Tick 1、Band0 の x=330 付近への移動が確認できた。 [再読込用 SGP](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/reopen-meter/Project2/Segment1.sgp)

![第1小節を6/8にした保存を別プロセスで再読込](figures/seg-tempo-bounds-46-reopened-meter.jpg)

![再読込後の6/8、Measure 1](figures/seg-tempo-bounds-47-reopened-meter-properties.jpg)

![再読込後の87.00は Tick 1](figures/seg-tempo-bounds-48-reopened-tempo-retimed.jpg)

## 絶対時刻0の重複レコードを順番違いで読む

前回の固定入力から、Tempo と TimeSig の先頭を各2件にした SGP を2種類作った。先頭以外のレコード、グループ、Sequence、Bands は同じ。両方を専用コピーで順番に開いた。先頭付近の Tempo 行には斜体で最初のレコードが表示され、開いた直後の Transport と TimeSig は後ろのレコードの値を示す。第1小節第1拍を選んで `Cycle Tempos` を実行すると、もう1件が斜体で表示される。F11 の Measure・Beat・Tick は4回とも `1・1・0`。 [比較用素材の生成](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/prepare-comparisons.py)

| 素材 | 0クロックでの Tempo 入力順 | 初期表示の Tempo 行／Transport | 0クロックでの TimeSig 入力順 | TimeSig の先頭と次の太線 |
| --- | --- | --- | --- | --- |
| [AB](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/head-ab/Project2/Segment1.sgp) | 90.00、135.00 | 90.00／135.00 | 4/4、6/8 | 6/8、x=386〜387 |
| [BA](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/head-ba/Project2/Segment1.sgp) | 135.00、90.00 | 135.00／90.00 | 6/8、4/4 | 4/4、x=423〜424 |

元の順番を保持した Tempo 2件が各保存の0クロックに残った。TimeSig の0クロックには、画面に出た後ろのレコードだけが残った。9,216クロックにあった6/8は両方に保存された。 [AB 再保存](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/109-save-head-ab.sgp) · [BA 再保存](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/saved/120-save-head-ba.sgp)

![先頭を 4/4・6/8 の順に置くと6/8。Transport は135.00](figures/seg-tempo-bounds-51-head-ab-meter.jpg)

![AB素材の先頭 Tempo。最初に選択される90.00、1・1・0](figures/seg-tempo-bounds-52-head-ab-first.jpg)

![AB素材で Cycle 後の135.00、1・1・0](figures/seg-tempo-bounds-53-head-ab-second.jpg)

![逆順では先頭4/4。Transport は90.00](figures/seg-tempo-bounds-54-head-ba-meter.jpg)

![BA素材の先頭 Tempo。最初に選択される135.00、1・1・0](figures/seg-tempo-bounds-55-head-ba-first.jpg)

![BA素材で Cycle 後の90.00、1・1・0](figures/seg-tempo-bounds-56-head-ba-second.jpg)

## 応答停止からの再読込と終了状態

TimeSig 移動を Ctrl+Z で戻して保存した後、`File → Close Project Project2`。ツリーと編集画面が閉じた状態で Transport に `Segment1.sgp: Segment1` が残った。次の Open Project ボタンを押した時点でタイトルに「応答なし」が出た。調査用 Producer の応答が停止し、DWM が同じウィンドウの応答停止表示を出したことをプロセス一覧で確認。作業中の SGP が保存物と SHA-256 一致していることを確認し、該当する調査用プロセスを終了した。起動前に0プロセスであることを照合してから同じ EXE を起動し、上記の再読込と比較を続けた。停止の誘発条件は追試に残す。 [実行記録](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/run.json) · [保存値の照合](../../../work/original-gui/SEG-09-tempo-boundaries/20261115T055832460Z/audit.json)

![Project を閉じた直後。ツリーと編集画面が消え、Transport の選択が残る](figures/seg-tempo-bounds-41-closed-before-hang.jpg)

![次の Open Project 操作時にタイトルが応答なし](figures/seg-tempo-bounds-42-unresponsive.jpg)

![応答停止のコピーを終了後、別プロセスで起動](figures/seg-tempo-bounds-43-restart.jpg)

終了時は Project を閉じ、View の調査用4項目を表示。応答する Producer 1プロセスを確認した。音での判定、複数グループで同時刻に競合する拍子、Tempo 入力の別ロケールは追試対象。 [調査計画](README.md)

![View のチェックは調査用4項目](figures/seg-tempo-bounds-58-final-view.jpg)

![最後の待機画面。空の Project Tree と灰色の作業領域](figures/seg-tempo-bounds-59-final-idle.jpg)
