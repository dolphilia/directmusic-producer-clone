# SEG-15 Marker と Enter Switch Point の部分範囲貼り付け

DirectMusic Producer 5.3.0.900 の原版コピーで、別 Segment への Marker Track の部分範囲貼り付けを試した。本体は 946 × 352 px、倍率 x50%。座標の原点は本体画像の左上。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。画像の黒い矢印と青い光は操作ツールによる表示。 [単一項目と全選択の前回調査](seg-15-cross-group-paste.md#2-marker-と-enter-switch-point)

## 1. トラックと時間範囲の選択

入力は MarkerRange Project 内の `A-Source.sgp`（Donor）と `B-Other.sgp`（Receiver）。どちらも 4/4 の6小節、1四分音符は768クロック、1 Grid は192クロック。**1: Marker** の上段が **Marker**（通常は青）、下段が **Enter Switch Point**（通常は緑）。**2: Marker** の上下段にも対照用のイベントを置いた。

1. Donor の **1: Marker** の行で、トラック名より左にある細い欄を `(187,198)` でクリックする。撮影画像では、黒い操作ポインターの横に白い横向きの矢印が見える。
2. ルーラー上で `(370,137) → (467,137)` をドラッグすると、第2小節の範囲が濃色になる。**1: Marker** の左端が赤く、同じ区間の上段・下段が暗くなる。区間内のイベントは両段とも赤、区間外と **2: Marker** のイベントは通常色。Status Bar の Offset は **00:00:02.000**。
3. **Edit → Copy** または Ctrl+C。コピー元のルーラーでは `3072 ≤ 時刻 < 6144` にあった上段3件と下段4件が対象になった。第3小節頭の6144には両種を置いたが、どちらもコピーされなかった。空きの多い位置に貼り付けて個々の時刻を確認した。 [Copy の操作記録](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/captures/06-marker-range-copy-menu-a11y.json) · [入力の全時刻](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/fixture.json)

![Donor の初期状態。Group 1 と Group 2 に青い Marker と緑の Enter Switch Point](figures/seg-marker-range-01-donor.jpg)

![Group 1 のトラック名左にある細い欄をクリック](figures/seg-marker-range-02-gutter-click.jpg)

![第2小節を1小節分選択。左端が赤い Group 1 だけで上下段が暗くなり、対象イベントが赤い](figures/seg-marker-range-03-one-bar.jpg)

![ルーラーで範囲を作り、Edit の Copy を選べる状態](figures/seg-marker-range-04-copy-menu.jpg)

## 2. 下段へ貼り付け

Receiver の **1: Marker** の下段 `(420,207)` をクリックする。タイムラインの位置線は第2小節第3拍、Status Bar の Offset は **00:00:03.000**。ここで Ctrl+V または **Edit → Paste → Merge**。Merge を保存してから Ctrl+Z で取り消し、同じ位置に **Edit → Paste → Overwrite** を実行して Ctrl+S。

| 種類 | Donor の範囲内の時刻 | Receiver の4608を基準に貼り付いた時刻 |
| --- | --- | --- |
| 上段 Marker | 3264、4224、5376 | 4800、5760、6912 |
| 下段 Enter Switch Point | 3456、4224、4608、5760 | 4992、5760、6144、7296 |

貼り付け位置4608に、各イベントがコピー範囲の先頭3072から離れていた分を加える。先頭の Marker は192クロック後方、先頭の Enter Switch Point は384クロック後方。コピー範囲の先頭にあった空きを保持する。下段を入口にしても、Marker は上段、Enter Switch Point は下段に入る。同じ時刻5760に両種が並ぶ。

Merge では既存のイベントがすべて残った。同種で同じ時刻のイベントは1件にまとまる。Receiver の Group 1 は両段24件ずつから上段25件・下段24件になり、新規の時刻は上段の6912だけ。Overwrite では上段12件・下段13件になった。どちらも貼り付けたイベントが赤く表示される。Group 2 の時刻は操作前と一致。 [Merge の保存](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/snapshots/merge/B-Other.sgp) · [Overwrite の保存](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/snapshots/overwrite/B-Other.sgp)

![貼り付け前の Receiver。Group 1 に境界付近の既存イベントがある](figures/seg-marker-range-05-receiver.jpg)

![Receiver の下段をクリック。位置線と Offset 3.000 秒](figures/seg-marker-range-06-lower-anchor.jpg)

![Merge の直後。既存の青・緑のイベントと、選択された赤い貼り付け項目](figures/seg-marker-range-07-merge.jpg)

![Merge の Undo 後。選択を解除し、元の上下段を表示](figures/seg-marker-range-08-merge-undo.jpg)

![Edit の Paste サブメニューに Merge と Overwrite](figures/seg-marker-range-09-paste-menu.jpg)

![Overwrite 直後。Group 1 の範囲内が置き換わり、Group 2 は通常色](figures/seg-marker-range-10-overwrite.jpg)

## 3. 1小節と半小節で消去端を比較

専用の別 Project で、Receiver の4608、6144、7680の前後に、上段・下段とも1クロックごとに比較用イベントを置いた。Donor は同じ音楽データ。時間範囲の始点を3072に固定し、右端を第3小節頭と第2小節第3拍に変えた。半小節のドラッグは `(370,137) → (419,137)`。

各範囲をまず別の空き位置 `(576,206)`、クロック9600へ Merge して、貼り付けられる項目を確認した。1小節では Marker が9792・10752・11904、Enter Switch Point が9984・10752・11136・12288に入った。半小節では Marker が9792・10752、Enter Switch Point が9984・10752に入った。ルーラーの右端に一致する時刻の項目は、1小節で両種の6144、半小節で下段の4608が範囲外だった。

Merge の Undo 後、元の Receiver に戻ったことを保存値で確認し、同じ位置4608で Overwrite。上段・下段のそれぞれで、両端の前後を次のように確認した。

| Donor の範囲 | 画面上の貼り付け先の端 | 開始直前に残る | 消え始める | 最後に消える | 直後に残る |
| --- | --- | ---: | ---: | ---: | ---: |
| 1小節、3072〜6144 | 4608〜7680 | 4511 | 4512 | 7583 | 7584 |
| 半小節、3072〜4608 | 4608〜6144 | 4511 | 4512 | 6047 | 6048 |

この 4/4・1 Grid が192クロックのケースでは、Overwrite の消去範囲は画面上の範囲を半 Grid（96クロック）だけ手前にずらした区間と一致した。左端を含み、右端の1クロック手前まで消える。1小節では最後に貼り付く時刻7296より後方の既存イベントも7583までは消える。Group 2 は両条件で保持。1小節の Overwrite を Undo すると、全イベントの時刻が試験前に戻った。 [境界測定用の入力](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/scan-fixture.json) · [1小節の保存](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/snapshots/scan-long-overwrite/B-Other.sgp) · [半小節の保存](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/snapshots/scan-short-overwrite/B-Other.sgp)

![1小節分を後方の空き位置へ Merge。上下段のコピー項目を個別に識別できる](figures/seg-marker-range-15-one-bar-empty.jpg)

![1小節分の Overwrite。比較用の既存項目が消えた区間に赤い項目が入る](figures/seg-marker-range-16-one-bar-boundary.jpg)

![半小節の選択。第2小節の後半と Group 2 は選択外](figures/seg-marker-range-17-half-bar.jpg)

![半小節を後方へ Merge。上下2件ずつが赤い](figures/seg-marker-range-18-half-bar-empty.jpg)

![半小節の Overwrite。1小節の試験で消えた右側の既存項目が残る](figures/seg-marker-range-19-half-bar-boundary.jpg)

## 4. Properties と別起動

1小節の Overwrite 後、貼り付けた下段のイベントをクリックして F11 を開くと、今回の押下では複数選択が続き、**Multiple Markers Selected** と時刻欄の0が灰色で表示された。Properties を閉じ、下段の空白をクリックしてから、改めて下段の7296を選んで F11。Type は **Enter Switch Point**、時刻は **Measure 3、Beat 2、Grid 3、Tick 0**。

通常終了して別プロセスで開き直すと、1小節と半小節の両方の保存結果を復元した。1小節の Receiver の上段6912を単独で選ぶと **Marker、Measure 3、Beat 2、Grid 1、Tick 0**。開いた直後は Marker が青、Enter Switch Point が緑で、範囲の濃色と赤い項目選択は表示されなかった。両方の .sgp は閉鎖前後と別プロセスで再読込した時点で一致。 [1小節の再読込](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/snapshots/reopened/B-Other.sgp) · [半小節の再読込](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/snapshots/scan-reopened/B-Other.sgp)

![複数選択が続いた場合の Properties。Type は Multiple Markers Selected、時刻欄は灰色](figures/seg-marker-range-11-multiple-properties.jpg)

![空白をクリックしてから選び直した下段7296の Properties](figures/seg-marker-range-12-enter-properties.jpg)

![1小節の Overwrite 保存結果を別起動で開いた直後](figures/seg-marker-range-13-reopened.jpg)

![別起動後に選んだ上段6912の Properties](figures/seg-marker-range-14-marker-properties.jpg)

![半小節の Overwrite を別プロセスで再読込。上段は青、下段は緑](figures/seg-marker-range-20-boundary-reopened.jpg)

## 証拠と終了状態

- 凍結入力と実行ファイルのハッシュ、18時点の計54ファイル、Group 2 とコピー元の保存値、別プロセスでの再読込を照合した。1小節の最初の Overwrite の直後に Edit メニューを閉じて行った Ctrl+Z の試行では、保存した時刻が Overwrite のままだった。取り消しで基準値が戻った結果は、比較用の密な入力で確認した。 [照合コード](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/audit_marker_range.py) · [全保存値と残った境界](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/audit.json)
- 初回は Open Project の入力パスにフォルダー名を重ねて入力したため、正しいパスで開き直した。最後は元の原版コピー1件で Project を閉じ、最大化、x50%、View は調査用4項目。 [初回の Open Project](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/captures/MarkerRange-project-check-4-a11y.json) · [21枚の出典・寸法・ハッシュ](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/published-figures.json) · [終了時のプロセス](../../../work/original-gui/SEG-15-marker-range-paste/20261116T031055964Z/captures/99-original-processes.json)

![終了時の View。Project Tree、Standard Toolbar、Status Bar、Transport Controls のみオン](figures/seg-marker-range-21-final-view.jpg)
