# SEG-14　Variation Choices の条件ボタンとドラッグ

[調査計画](README.md) · [行の貼り付けと Enable](seg-14-variation-choices-rows.md) · [試験入力](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/fixture.json) · [赤い行の照合](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/selection.json) · [保存値の差分](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/save-measurements.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 のコピー。作業画面は **946×319 px**。Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示。小さいウィンドウでは下段と右端の列が見切れるため、比較には表示されている行1〜9と Functions・Root のセルを使った。青い光と太い矢印は操作ツールの表示。

## 行と条件を押し分ける

前回の `SegmentPattern.sgp` の凍結入力を複製した。PChannel 11、Variation 1〜4は有効で、5〜32は網掛けの無効行。Segment の Pattern Part にある音符と疑問符のボタンで、32行の Variation Choices を開く。今回の座標は画像左上が原点。行選択ボタンは x=218、行の中心は y=138から18 px刻み。左隣 x=207付近は行番号。最初の Functions の **I** は x=235、**v** は x=495付近。Root の **b** は x=709。 [素材準備](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/prepare_modifiers.py)

- 行ボタン 1 → 3 をクリックすると、赤い行も1から3へ移った。赤い3を再クリックしても3は赤い。選択済み3から1へドラッグした回は終了点の1だけが赤かった。別の行を選んでから未選択の1→3をドラッグすると、1と3が赤い。
- 行1・3が選択されたとき、行2の番号を押しても赤い行は1・3のまま。行2の **I** を左クリックすると、両方の行選択を解除して行2の I だけをオフにする。行1を選択し直して同行の I を左クリックしたときも、選択を解除してセルをオフにする。
- 赤い行がないとき、条件セルを右クリックすると **Copy Row(s)** などが灰色。行3を選択している状態で行2の I を右クリックした回は行3を維持し、**Copy Row(s)** が有効。行4の選択ボタンを右クリックした回は、赤い選択が行4へ移った。

![Pattern Part の音符と疑問符から開く](figures/var-cell-01-17-resized-segment-0.jpg)

![開いた直後の行1〜4と網掛けの行5以降](figures/var-cell-02-18-rows-choices-open-0.jpg)

![行1をクリック](figures/var-cell-03-20-row1-0.jpg)

![行3へ選択が移る](figures/var-cell-04-21-plain-row3-0.jpg)

![行3を再クリックしても選択を維持](figures/var-cell-05-22-row3-repeated-0.jpg)

![選択済み3から1へドラッグした直後](figures/var-cell-06-23-selected-row3-to-1-0.jpg)

![未選択の1から3へ。赤いのは1と3](figures/var-cell-07-25-unselected-row1-to-3-0.jpg)

![行2の番号を押した後も赤いのは1と3](figures/var-cell-08-26-row2-number-0.jpg)

![行2の I を左クリック。赤い行がなくなる](figures/var-cell-09-27-cell-i-row2-among-sparse-0.jpg)

![保存直後。オフの I は灰色](figures/var-cell-10-s01-row2-i-off-saved-0.jpg)

![赤い行のない状態で条件を右クリック](figures/var-cell-11-28-context-i-row1-1.jpg)

![行1を選択し直す](figures/var-cell-12-31-select-row1-0.jpg)

![選択した行1の I を押した後](figures/var-cell-13-32-cell-i-row1-from-selected-0.jpg)

![行3を選択中に行2の I を右クリック](figures/var-cell-14-39-context-i-row2-with-row3-selected-1.jpg)

![メニューを閉じると行3の赤が残る](figures/var-cell-15-40-dismiss-condition-context-0.jpg)

![行4の行ボタンを右クリックした後は行4が赤い](figures/var-cell-16-42-dismiss-row-context-0.jpg)

## 網掛けの上から1条件を有効にする

網掛けの行5で **I** を左クリックすると、網掛けが消え、I だけが黒い文字になる。行5の条件値は `0x20000000 → 0x20000001`。I をもう一度押すと行5は網掛けに戻り、条件値も `0x20000000` に戻った。行6では Root の **b** で同じ操作を行い、`0x20000000 → 0x20400000 → 0x20000000` を確認した。最初のクリックで各行の無効ビットが下がり、最後の条件を外すと立つ。右クリックメニューの **Enable** で既定の全条件 `0x7FFFFFFF` が入る動作は前回採取。 [Enable の比較](seg-14-variation-choices-rows.md#無効行をコピーした場合と-enable-の復帰値)

![無効行5の I をクリックした直後](figures/var-cell-17-34-disabled-row5-i-0.jpg)

![保存後。行5は I だけ有効](figures/var-cell-18-s03-disabled-i-nochange-saved-0.jpg)

![I を外した行5は再び網掛け](figures/var-cell-19-35-disabled-row5-click-i-again-0.jpg)

![無効行6の Root にある b をクリック](figures/var-cell-20-36-disabled-row6-root-b-0.jpg)

![行6は b だけ有効](figures/var-cell-21-s05-row6-b-only-saved-0.jpg)

![b を外した行6も網掛けに戻る](figures/var-cell-22-37-row6-root-b-again-0.jpg)

## 条件セルからドラッグする

- 行3の I から同行の v へ横にドラッグすると、I と v がオフになった。この試行で間のセルは変わらなかった。
- 行1の v から行4の v へ縦にドラッグすると、両端の v がオフになり、行2の v はオンのまま。
- v がオフの行4から、v がオンの行2へ上向きにドラッグすると、行4の v がオンになり、終点の行2もオンのまま。今回の終了点では、開始点を押して切り替えた値にそろう挙動を確認した。
- 採取したドラッグは開始点と終了点を指定した1ストローク。途中を一セルずつ通るときの描画と、押下中のカーソルは追試。

![行3の I から v へ横にドラッグした直後](figures/var-cell-23-43-horizontal-i-to-v-row3-0.jpg)

![行3は I と v がオフ](figures/var-cell-24-s07-horizontal-cell-drag-saved-0.jpg)

![v の列で行1から行4へ](figures/var-cell-25-44-vertical-v-row1-to-4-0.jpg)

![行1と4の v がオフ、行2の v はオン](figures/var-cell-26-s08-vertical-cell-drag-saved-0.jpg)

![オフの行4からオンの行2へ](figures/var-cell-27-45-mixed-v-row4-to-2-0.jpg)

![行4の v はオンになり、行2もオン](figures/var-cell-28-s09-mixed-v-drag-saved-0.jpg)

| 原版の保存 | 操作 | 無効ビット | 変更行の保存値 |
| --- | --- | --- | --- |
| [S01](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S01-row2-i-off.sgp) | 行2の I を押す | `0xFFFFFFF0` | 2行 `0x7FFFFFFE` |
| [S02](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S02-row1-i-off.sgp) | 選択済み行1の I を押す | `0xFFFFFFF0` | 1行 `0x7FFFFFFE` |
| [S03](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S03-disabled-i-only.sgp) | 無効行5の I を押す | `0xFFFFFFE0` | 5行 `0x20000001` |
| [S04](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S04-row5-i-off.sgp) | 行5の I を再度押す | `0xFFFFFFF0` | 5行 `0x20000000` |
| [S05](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S05-row6-b-only.sgp) | 無効行6の b を押す | `0xFFFFFFD0` | 6行 `0x20400000` |
| [S06](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S06-row6-b-off.sgp) | 行6の b を再度押す | `0xFFFFFFF0` | 6行 `0x20000000` |
| [S07](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S07-horizontal-cell-drag.sgp) | 行3の I から v へ | `0xFFFFFFF0` | 3行 `0x7FFFF7FE` |
| [S08](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S08-vertical-cell-drag.sgp) | v で行1から行4へ | `0xFFFFFFF0` | 1行 `0x7FFFF7FE`、4行 `0x7FFFF7FF` |
| [S09](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S09-mixed-v-drag.sgp) | v で行4から行2へ | `0xFFFFFFF0` | 4行 `0x7FFFFFFF` |
| [S10](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S10-persist-partial-rows.sgp) | 行5と6を1条件ずつオン | `0xFFFFFFC0` | 5行 `0x20000001`、6行 `0x20400000` |
| [S11](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/saved/S11-reopened-on-disk.sgp) | Project を開き直す | `0xFFFFFFC0` | 一致 |

後続の比較では元画像の列名も再確認した。このページでドラッグした列は x=495付近の小文字の **v**。Ctrl・Shift の比較で使用した大文字の **V** はその左隣。 [Variation Choices の Ctrl・Shift と選択範囲](seg-14-variation-choices-key-click.md)

## 再読込と修飾キーの追試

行5の I と行6の b をオンに戻して **File > Save SegmentPattern.sgp**。Project を閉じて同じプロセスで開き直し、Variation Choices に戻ると行5には I、行6には b だけが残った。再読込した SGP は閉じる前の保存と全バイト一致。全時点でノート、CC、表示 Variation は一致した。

Shift・Ctrl の比較に向けてスクリーンキーボードと Windows の固定キーを試した。今回の入力では Shift・Ctrl の保持を確認できず、修飾キー付きクリックは追試に残る。固定キーは開始時の値へ復元済み。 [固定キーの確認結果](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/captures/pilot-api-lock.jsonl) · [復元の記録](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/captures/pilot-sticky-restored.json)

![行5の I と行6の b をオンにした保存前](figures/var-cell-29-47-restore-b-only-row6-0.jpg)

![再読込後。行5の I と行6の b だけが有効](figures/var-cell-30-55-readback-choices-0.jpg)

![作業終了時の View。4項目が表示](figures/var-cell-31-57-final-view-1.jpg)

掲載画面 31 枚、原版で保存した10点と再読込後の同一ファイル1点。 [画像対応表](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/published-figures.json) · [照合結果](../../../work/original-gui/SEG-14-variation-choices-modifiers/20261115T133430131207Z/audit.json)
