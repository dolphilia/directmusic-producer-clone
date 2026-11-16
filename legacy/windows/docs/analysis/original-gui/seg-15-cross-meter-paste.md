# SEG-15 拍子の異なる Segment への Sequence 貼り付け

DirectMusic Producer 5.3.0.900 の原版コピーで、4/4 と 6/8 の Segment 間で Sequence の Merge・Overwrite を両方向に試した。親ウィンドウは 946 × 352 px、倍率は x50%。座標は画像左上からの位置。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。青い光と黒いポインターは操作ツールによる表示。 [同じ拍子でのグループ間・文書間の比較](seg-15-cross-group-paste.md)

## 入力

同じ Project 内の `A-Source.sgp`（Donor）と `B-Other.sgp`（Receiver）を使った。各 Segment は6小節で、Group 1 に TimeSig、Sequence、Band の各トラックがある。1四分音符は768クロック。拍子は第1小節頭から固定、1拍あたり4 Grid。両方を別のエディターで開き、Tree の論理行で切り替えた。

| Segment の拍子 | 1小節 | 1拍 | 1 Grid | x50% での小節線の間隔 |
| --- | ---: | ---: | ---: | ---: |
| 4/4 | 3072 | 768 | 192 | 約96 px |
| 6/8 | 2304 | 384 | 96 | 約72 px |

Donor は第2小節に C5、D5、E5、前後の小節に選択範囲外を識別する2音を置いた。Receiver はコピー元と別の音高に比較用ノートを置き、貼り付け時に残るかを識別した。消去端を測る試験では、右端の候補を含む区間に長さ1のノートを1クロック間隔で置いた。左端より192クロック前には、貼り付け位置をまたぐ長さ768の長音を置いた。 [固定入力の作成](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/prepare_cross_meter.py) · [拍子・全ノートの値と凍結入力のハッシュ](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/fixture.json)

![コピー元 4/4 の6小節。第2小節に低い順に C5、D5、E5](figures/seg-cross-meter-01-4-4-source.jpg)

## 1. ルーラーの時間範囲だけを指定

1. 4/4 の Sequence のトラック名をクリックし、ルーラーで `(372,137) → (468,137)` をドラッグした。第2小節の先頭近くから第3小節頭までが濃色。左端の位置線は第2小節の第1 Grid 後にあり、Status Bar の **Offset は 00:00:02.125**。ピアノロールの3音は青色のまま。
2. **Edit → Copy** は有効だった。Copy を実行し、6/8 の Receiver を開き、第2小節頭の空セルをクリックした。ここではピアノロールが薄黄色になり、**Offset は 00:00:01.500**。**Edit → Paste** に **Merge** と **Overwrite** が表示された。
3. **Merge** を選んで Ctrl+S。貼り付け先の Sequence は操作前と同じ22音で、各ノートの位置・長さ・音高・ベロシティは一致した。Ctrl+Z 後もノートは同じ。最初の保存で RIFF のトラックの並びは変わったため、ノートは全フィールドを読み取って照合した。 [Copy 選択直前のメニュー](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/captures/FourToSix-copy-menu-a11y.json) · [このときの Receiver の保存](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/snapshots/FourToSix/ruler-merge/B-Other.sgp)

![ルーラーだけが濃色になり、Sequence の3音は青のまま](figures/seg-cross-meter-02-ruler-range.jpg)

![時間範囲を指定したときの Edit。Copy を選択できる](figures/seg-cross-meter-03-ruler-copy-menu.jpg)

![6/8 の Receiver 初期画面。4/4 より小節線の間隔が狭い](figures/seg-cross-meter-04-6-8-target.jpg)

![Receiver の第2小節頭の空セルをクリックし、Offset は1.500秒](figures/seg-cross-meter-05-paste-anchor.jpg)

![Edit の Paste サブメニューに Merge と Overwrite](figures/seg-cross-meter-06-paste-modes.jpg)

![ルーラーの範囲をコピーして Merge した直後。貼り付けられたノートは現れない](figures/seg-cross-meter-07-ruler-merge.jpg)

## 2. 矩形でノートを選んで貼り付け

4/4 の Donor で、ピアノロールの `(369,219) → (464,301)` を空セルからドラッグすると、第2小節の3音だけが赤くなった。Ctrl+C のあと、6/8 の Receiver の第2小節頭 `(348,290)` をクリックして Ctrl+V で Merge。クリックした空セルとは異なる音高に3音が赤く現れ、既存の青いノート22音はすべて残った。保存後、Ctrl+Z で矩形コピーの Merge を取り消すと22音へ戻った。同じ位置を選び直し、**Edit → Paste → Overwrite** を実行して Ctrl+S。

逆向きでは 6/8 の Donor の `(346,219) → (417,301)` をドラッグして3音を選択。4/4 の Receiver の第2小節頭 `(372,290)` に Merge と Overwrite を順に試した。Merge を保存してから Undo を挟み、初期のノートへ戻したことを確認して Overwrite を実行した。

| 方向 | 元の開始クロック C5 / D5 / E5 | 確定した貼り付け位置 | Merge・Overwrite 後の開始クロック C5 / D5 / E5 |
| --- | --- | ---: | --- |
| 4/4 → 6/8 | 3264 / 3840 / 4848 | 2304 | 2304 / 2880 / 3888 |
| 6/8 → 4/4 | 2496 / 2976 / 3936 | 3072 | 3072 / 3552 / 4512 |

どちらも、選択した先頭音が貼り付け位置と一致する。後続音の開始はコピー元の先頭音からの差をクロック単位で維持した。貼り付け先の Grid に収まらない時刻も維持した。音高は MIDI 60 / 62 / 64、長さは 132 / 299 / 600、ベロシティは 90 / 96 / 102、内部のオフセットは全音0。PChannel は元の1から Receiver の3に変わった。Donor のファイルは各ケースの全採取点で操作前とバイト単位で一致した。 [ノートのフィールドごとの照合](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/audit.json)

![4/4 のピアノロールで第2小節の3音を矩形選択。前後の2音は青](figures/seg-cross-meter-08-note-selection.jpg)

![6/8 への Merge 直後。既存音の青に、追加した3音の赤が加わる](figures/seg-cross-meter-09-note-merge.jpg)

![Ctrl+Z 後。Merge した3音が消えて既存音が残る](figures/seg-cross-meter-10-note-undo.jpg)

![6/8 への Overwrite 直後。手前の青い長音を残し、赤い3音に置換](figures/seg-cross-meter-11-overwrite.jpg)

![逆方向のコピー元。6/8 の第2小節にある3音](figures/seg-cross-meter-15-6-8-source.jpg)

![6/8 での矩形選択。第2小節の3音が赤](figures/seg-cross-meter-16-reverse-selection.jpg)

![4/4 への Merge 直後。比較用の短音と貼り付けた3音を表示](figures/seg-cross-meter-17-reverse-merge.jpg)

![4/4 への Overwrite 直後。境界までの既存音が消え、境界の外側の音が残る](figures/seg-cross-meter-18-reverse-overwrite.jpg)

## 3. Overwrite で消える音の端

消去端を1クロック間隔で測った。比較用ノートには複数の音高を使い、両端の手前・直後にも既存音を置いた。開始が左端より前で、長さ768のため範囲内へ伸びる音は、長さを変えずに残った。

| 方向 | 先頭より1クロック前に開始、残る | 先頭の開始、消える | 末尾音の開始＋長さ、消える | 次のクロックに開始、残る |
| --- | ---: | ---: | ---: | ---: |
| 4/4 → 6/8 | 2303 | 2304 | 3888 + 600 = 4488 | 4489 |
| 6/8 → 4/4 | 3071 | 3072 | 4512 + 600 = 5112 | 5113 |

どちらもこの区間内に開始する比較用の608音が消え、3音が貼り付いた。4/4 → 6/8 は 1499音から894音、6/8 → 4/4 は1643音から1038音。6/8 → 4/4 の Merge は1646音。間引いた比較用ノート22音の 4/4 → 6/8 では、Overwrite で11音を消して3音を追加し、14音になった。今回のコピー元では末尾音が3音のうち最後に終わる。先に始まる音の終端が末尾音を越える条件と、Segment 終端を越える貼り付けは追試に残る。 [消去端を測った6/8 の SGP](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/snapshots/FourToSixBoundary/overwrite/B-Other.sgp) · [消去端を測った4/4 の SGP](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/snapshots/SixToFourBoundary/overwrite/B-Other.sgp)

![6/8 の境界照合用入力への Overwrite。右側の比較用ノートは青で残る](figures/seg-cross-meter-14-6-8-scan-overwrite.jpg)

## 4. 別起動と Properties の表示

Project を閉じて Producer を通常終了し、同じ検証用コピーを再起動した。4/4 → 6/8 の22音の入力を使った試験と 6/8 → 4/4 の消去端試験で、Receiver の Overwrite の結果が青いノートで復元された。再読込した .sgp は Overwrite を保存した直後とバイト単位で一致した。

貼り付けた中央の **D5** を選んで F11 を開くと、どちらも Velocity は96、長さは保存値で299クロック。Sequence Properties の時刻欄では、貼り付け先に応じて次の値を表示した。Start と End は Bar / Beat / Grid / Tick。Duration は小節・拍・Grid の **数** と表示上の Tick。

| Receiver | D5 の開始クロック | Start Time | End Time | Duration |
| --- | ---: | --- | --- | --- |
| 6/8 | 2880 | 2 / 2 / 3 / 0 | 2 / 3 / 2 / 11 | 0 / 0 / 3 / 11 |
| 4/4 | 3552 | 2 / 1 / 4 / −96 | 2 / 2 / 1 / 11 | 0 / 0 / 2 / −85 |

4/4 で Start の Grid 4 は第2小節頭から576クロックの位置。表示の Tick −96 を加えると `3072 + 576 − 96 = 3552`。Duration の `192 × 2 − 85 = 299` もファイルの値と一致する。両方とも RIFF で論理時刻と物理開始クロックは一致し、ノートの保存オフセットは0だった。

![6/8 の Receiver を別起動で開き、追加音と残った既存音が青で復元](figures/seg-cross-meter-12-6-8-reopened.jpg)

![再読込した 6/8 側の D5。Start の Tick は 0、Duration の Tick は 11](figures/seg-cross-meter-13-6-8-note-properties.jpg)

![4/4 の Receiver を別起動で開き、Overwrite の結果を復元](figures/seg-cross-meter-19-4-4-reopened.jpg)

![再読込した 4/4 側の D5。Start の Tick に −96、Duration に −85](figures/seg-cross-meter-20-4-4-note-properties.jpg)

## 実行記録

- 凍結入力・元の素材のハッシュを再確認し、3ケース、17時点、計51ファイルを照合した。Project を開く際、初回は配置フォルダーが Project と同名でなかったため読み込みを拒否された。作業コピーをケース別の `MeterPaste` フォルダーへ置き、再試行した。 [初回のメッセージ](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/captures/FourToSix-project-check-4-a11y.json) · [保存値の照合コード](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/audit_cross_meter.py) · [照合結果](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/audit.json)
- この資料の21枚は撮影ファイルから同一バイトでコピーした。新しく作った検証用コピーは初回起動時に View の11項目がオンだったため、比較の前に不要な7項目を View からオフにした。終了時は元の原版コピーのみ、Project を閉じて最大化、x50%、表示は調査用4項目。 [撮影画像と寸法・ハッシュ](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/published-figures.json) · [終了時のプロセス](../../../work/original-gui/SEG-15-cross-meter-paste/20261116T024754978Z/captures/99-original-processes.json)

![最終状態の View。Project Tree、Standard Toolbar、Status Bar、Transport Controls のみオン](figures/seg-cross-meter-21-final-view.jpg)
