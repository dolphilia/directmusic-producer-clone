# SEG-07　Snap の4方式とピアノロールの表示端

[調査計画](README.md) · [ノート移動と伸縮](seg-07-note-drag-resize.md) · [横スクロールとズーム](seg-03-horizontal-viewport.md) · [実行記録](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/run.json) · [画像対応表](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/published-figures.json) · [28保存の照合](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示し、親と Segment 子ウィンドウを最大化。画像は全景1280×752 px、Properties 391×200 px。x と y の原点は各画像の左上。青い光と黒い矢印は操作ツールの表示。比較は停止中に行った。

前回の2音入り Segment を元に、D5 の長さだけを959から8,191クロックに伸ばした。長い矩形の内側でドラッグの始点と終点を指定できる。C5 は開始192クロック・長さ191。D5 は論理時刻3,072とオフセット576の和で開始3,648、x=452〜852、y=263〜272 付近。4/4で1小節3,072クロック、1拍768、1グリッド192。横倍率は0.048828125 px/クロック。4種類の Snap は同じ入力から作った独立した Project2 を順番に開いて比較した。 [固定入力](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/inputs/snap/Project2/Segment1.sgp) · [素材の生成](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/prepare.py) · [素材の照合表](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/fixture.json)

![4/4 の2音。長い D5 は x=452〜852、短い C5 は先頭近く](figures/seg-note-snap-01-baseline.jpg)

## 4方式で同じ位置に Insert

ピアノロールの空セルで右クリックし、`Snap To` のサブメニューを開く。表示順とキーは None（Ctrl+E）、Grid（Ctrl+G）、Beat（Ctrl+T）、Barline（Ctrl+B）。対応するキーを押してからサブメニューのチェックを確認した。Esc でメニューを閉じ、同じ (552, 244) の E5 行を左クリック。赤い現在位置線は各方式とも x=552、クリック直後の Offset は `00:00:03.706`。Beat と Barline ではクリック位置の左から灰色の帯が描かれる。

Insert 直後の新しいノートは赤色で、前からある C5・D5 は青色。挿入後の赤い縦線はクリック位置から右へ進み、Status Bar の Note は新しいノートの開始秒、Offset は進んだ位置の秒を表示した。None と Grid ではどちらも0.125秒、Beat では0.500秒、Barline では2.000秒進んだ。新しいノートの開始時刻と現在位置線は表のとおり。

| Snap | 論理時刻＋オフセット | 開始（クロック） | 長さ（クロック） | F11 の Start Time | 挿入後の Note／Offset（秒） |
| --- | --- | ---: | ---: | --- | --- |
| [None](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/none-save-insert.sgp) | 5,568 + 125 | 5,693 | 96 | 2・4・3・-67 | 3.706／3.831 |
| [Grid](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/grid-save-insert.sgp) | 5,568 + 0 | 5,568 | 191 | 2・4・2・0 | 3.625／3.831 |
| [Beat](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/beat-save-insert.sgp) | 5,376 + 0 | 5,376 | 767 | 2・4・1・0 | 3.500／4.206 |
| [Barline](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/barline-save-insert.sgp) | 3,072 + 0 | 3,072 | 3,071 | 2・1・1・0 | 2.000／5.706 |

Grid、Beat、Barline の開始は、クリックを含むグリッド・拍・小節の先頭。長さは各単位より1クロック短い。None ではクリック位置に対応する5,693クロックで始まる。Properties は第2小節第4拍の第3グリッドから `-67` Tick と表す。SGP は前のグリッドの論理時刻に `+125` のオフセットを持つ。両表記の合計は同じ。4回とも E5 は MIDI 番号64、Velocity 100、PChannel フィールド0だった。

### None

![Snap To の None にチェック。Ctrl+E](figures/seg-note-snap-02-none-menu.jpg)

![None。E5 の (552, 244) をクリックした挿入前](figures/seg-note-snap-03-none-insert-aim.jpg)

![None で Insert。Note 3.706 秒、Offset 3.831 秒](figures/seg-note-snap-04-none-inserted.jpg)

![None。E5 の Start Time 2・4・3・-67](figures/seg-note-snap-05-none-insert-properties.jpg)

### Grid

![Snap To の Grid にチェック。Ctrl+G](figures/seg-note-snap-09-grid-menu.jpg)

![Grid。E5 の (552, 244) をクリックした挿入前](figures/seg-note-snap-10-grid-insert-aim.jpg)

![Grid で Insert。Note 3.625 秒、Offset 3.831 秒](figures/seg-note-snap-11-grid-inserted.jpg)

![Grid。E5 の Start Time 2・4・2・0](figures/seg-note-snap-12-grid-insert-properties.jpg)

### Beat

![Snap To の Beat にチェック。Ctrl+T](figures/seg-note-snap-16-beat-menu.jpg)

![Beat。E5 の (552, 244) をクリックした挿入前](figures/seg-note-snap-17-beat-insert-aim.jpg)

![Beat で Insert。Note 3.500 秒、Offset 4.206 秒](figures/seg-note-snap-18-beat-inserted.jpg)

![Beat。E5 の Start Time 2・4・1・0](figures/seg-note-snap-19-beat-insert-properties.jpg)

### Barline

![Snap To の Barline にチェック。Ctrl+B](figures/seg-note-snap-23-barline-menu.jpg)

![Barline。E5 の (552, 244) をクリックした挿入前](figures/seg-note-snap-24-barline-insert-aim.jpg)

![Barline で Insert。Note 2.000 秒、Offset 5.706 秒](figures/seg-note-snap-25-barline-inserted.jpg)

![Barline。E5 の Start Time 2・1・1・0](figures/seg-note-snap-26-barline-insert-properties.jpg)

## 同じ長音を同じ座標で横に動かす

各コピーで Sequence Properties を閉じ、Ctrl+Z で E5 の挿入を取り消した。保存したノートは最初の2音と一致した。D5 の (540, 268) をクリックし、同じ y の x=627 までドラッグ。始点は第2小節の後半、終点は第3小節の前半で、初期の D5 の矩形内にある。4条件で解放後も D5 は赤く、矩形が水平に移動した。

| Snap | 移動後の論理時刻 | オフセット | 移動後の開始 | 開始の差 |
| --- | ---: | ---: | ---: | ---: |
| [None](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/none-save-move.sgp) | 4,853 | 576 | 5,429 | +1,781 |
| [Grid](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/grid-save-move.sgp) | 4,800 | 576 | 5,376 | +1,728（9グリッド） |
| [Beat](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/beat-save-move.sgp) | 4,608 | 576 | 5,184 | +1,536（2拍） |
| [Barline](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/barline-save-move.sgp) | 6,144 | 576 | 6,720 | +3,072（1小節） |

単位はクロック。Grid、Beat、Barline の差は始点と終点が属するグリッド、拍、小節それぞれの先頭間の差と一致した。D5 のオフセット576、長さ8,191、音高62、Velocity 100は全条件で同じ。Barline では小節を1つ横切り、解放した x=627 の差87 px に対してノートの移動量は小節幅の150 px。保存された開始は第3小節第1拍の第4グリッドで、元の小節内位置を保つ。 `segd` のオフセット120に None、Grid、Beat、Barline が順に0、1、2、3で保存された。 [4方式と取り消しの保存値](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/audit.json)

![None で入れた E5 を Ctrl+Z。元の2音に戻る](figures/seg-note-snap-06-none-undo.jpg)

![None。長い D5 の (540, 268) を選択](figures/seg-note-snap-07-none-before-move.jpg)

![None。x=627 で解放。開始 5,429 クロックの赤い D5](figures/seg-note-snap-08-none-after-move.jpg)

![Grid で入れた E5 を Ctrl+Z。元の2音に戻る](figures/seg-note-snap-13-grid-undo.jpg)

![Grid。長い D5 の (540, 268) を選択](figures/seg-note-snap-14-grid-before-move.jpg)

![Grid。x=627 で解放。開始 5,376 クロックの赤い D5](figures/seg-note-snap-15-grid-after-move.jpg)

![Beat で入れた E5 を Ctrl+Z。元の2音に戻る](figures/seg-note-snap-20-beat-undo.jpg)

![Beat。長い D5 の (540, 268) を選択](figures/seg-note-snap-21-beat-before-move.jpg)

![Beat。x=627 で解放。開始 5,184 クロックの赤い D5](figures/seg-note-snap-22-beat-after-move.jpg)

![Barline で入れた E5 を Ctrl+Z。元の2音に戻る](figures/seg-note-snap-27-barline-undo.jpg)

![Barline。長い D5 の (540, 268) を選択](figures/seg-note-snap-28-barline-before-move.jpg)

![Barline。x=627 で解放。開始 6,720 クロックの赤い D5](figures/seg-note-snap-29-barline-after-move.jpg)

## 右端の G5 と手動スクロール

画面端用のコピーには A4（開始64、長さ3,840）と G5（開始17,280、長さ5,000）を加えた。横スクロール0のとき、G5 の左端は x=1118、y=208 付近で、右端は画面外。G5 を選ぶと表示範囲に入る部分が赤くなる。None で短いドラッグを比較した。 [画面端用の入力](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/inputs/edge/Project2/Segment1.sgp)

| 操作 | 座標（y=208） | 解放後 |
| --- | --- | --- |
| 右端から少し内側 | x=1188 → 1227 | G5 は赤。開始17,280と長さ5,000。横位置0 |
| 時間領域の右縁 | x=1188 → 1257 | G5 は赤。開始・長さ・横位置は同じ |
| 縦スクロールバーの上 | x=1188 → 1268 | G5 は赤。開始・長さ・横位置は同じ |
| 見切れた G5 の中央寄り | x=1211 → 1243 | G5 は赤。開始・長さ・横位置は同じ |
| 手動スクロール後の同じ相対位置 | x=746 → 778 | 全体表示の G5 は赤。開始・長さは同じ |

右縁の試行後に Ctrl+Z と Ctrl+Y を実行し、ノートの開始・長さが同じ状態を確認した。続いて下の横スクロールバーのつまみを x=371 から530にドラッグすると、ルーラーと全トラックの時間領域が左に465 px動いた。G5 の全長が x=653〜897 付近に収まり、赤い選択は残った。 `segd` のオフセット128の横位置は0から9,523.2クロックになった。全体表示での2つの対照 (723→762、746→778) も G5 の時刻は同じ。今回の短いドラッグで自動スクロールは観測されず、G5 の試行から見切れの有無による移動可否は確定できない。 [右縁の保存](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/edge-right-save-move.sgp) · [手動スクロールの保存](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/edge-right-save-scrolled.sgp) · [全体表示からの試行](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/edge-matched-save-visible.sgp)

![画面端用の素材。絶対時刻0付近に A4、右に見切れた G5](figures/seg-note-snap-30-edge-baseline.jpg)

![右端に見切れた G5 を x=1188 で選び赤く表示](figures/seg-note-snap-31-right-selected.jpg)

![画面内の x=1227 で解放。G5 の表示位置と横スクロールは同じ](figures/seg-note-snap-32-right-inset.jpg)

![X=1257 の時間領域の右縁で解放。赤い選択が残る](figures/seg-note-snap-33-right-near-border.jpg)

![X=1268 の縦スクロールバー上で解放](figures/seg-note-snap-34-right-over-bar.jpg)

![右縁での試行後に Ctrl+Z。G5 の矩形は同じ](figures/seg-note-snap-35-right-undo.jpg)

![横スクロールバーのつまみを右へ。赤い G5 の両端を表示](figures/seg-note-snap-36-right-manual-scroll.jpg)

![見切れた G5 で x=1211 から x=1243 の試行後](figures/seg-note-snap-37-right-match-before-scroll.jpg)

![横に465 px 分進めた状態。G5 が全長見える](figures/seg-note-snap-38-right-match-scroll.jpg)

![同じ相対位置で x=746 から x=778 へ。G5 の矩形は同じ](figures/seg-note-snap-39-right-match-after-scroll.jpg)

### 左端が見切れた D5

同じ横位置9,523.2クロックで、D5 の左端は表示範囲外。画面内は x=274〜386 付近に長い矩形の一部が見える。None で (322, 268) → (345, 268) をドラッグすると、解放位置に水平の両矢印が出て、右端が x=409 付近まで伸びた。開始3,648のまま長さは8,191から8,662へ変わった。保存上の終了は11,839から12,310クロックへ移動した。 [D5 の伸縮後](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/edge-matched-save-left-clipped.sgp)

![スクロールで左端が画面外にある D5 を選択](figures/seg-note-snap-40-left-clipped-d5-before.jpg)

![左端が見切れた D5 の右端が23 px ほど伸びる](figures/seg-note-snap-41-left-clipped-d5-after.jpg)

## 時刻ゼロ付近と鍵盤上への解放

横スクロールを0にした別の専用コピーで、A4 の論理時刻0、オフセット64、開始64。y=328 で None のまま比較した。初期の左端は x=277 付近。ノート全体の移動を確認するため、先に右へ動かしてから、中央寄りから左へ46 px動かす対照も行った。

| 操作の順 | x の始点 → 終点 | 論理時刻 | オフセット | 開始 | 長さ |
| --- | --- | ---: | ---: | ---: | ---: |
| 初期 | — | 0 | 64 | 64 | 3,840 |
| 左へ | 337 → 305 | 0 | 64 | 64 | 3,840 |
| 右へ | 357 → 389 | 655 | 64 | 719 | 3,840 |
| 右への操作を Undo | — | 0 | 64 | 64 | 3,840 |
| 中央寄りから左へ | 401 → 355 | 0 | 64 | 64 | 3,840 |
| 右へ再度移動 | 357 → 389 | 655 | 64 | 719 | 3,840 |
| 正の状態から左へ | 425 → 379 | 0 | 64 | 64 | 3,840 |
| 鍵盤上へ解放 | 366 → 263 | 0 | 64 | 64 | 3,840 |

46 px は今回の倍率で約942クロックに相当する。正の論理時刻655から左へ移動できた範囲は655クロックで、論理時刻0に到達。実際の開始はオフセットを含む64クロック。鍵盤上に解放した後も A4 の赤い矩形が同じ位置に残った。これらの試行中、横スクロール位置は0。 [右へ移動した保存](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/edge-left-save-positive.sgp) · [Undo 後](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/edge-left-save-positive-undo.sgp) · [正の位置からゼロへ](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/edge-left-save-clamp-from-positive.sgp) · [鍵盤上で解放した後](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/saved/edge-left-save-keyboard-release.sgp)

![A4 を x=337 から x=305 へ。開始端と赤い選択が残る](figures/seg-note-snap-42-left-near-origin.jpg)

![A4 を x=357 から x=389 へ。32 px ほど平行移動](figures/seg-note-snap-43-left-positive.jpg)

![A4 の右移動を Undo。先頭付近へ戻る](figures/seg-note-snap-44-left-positive-undo.jpg)

![A4 を中央側から左へドラッグ。開始端はそのまま](figures/seg-note-snap-45-left-clamp-at-zero.jpg)

![正の論理時刻655クロックへもう一度移動](figures/seg-note-snap-46-left-before-clamp.jpg)

![左方向の46 px で先頭付近へ。論理時刻0、実開始64クロック](figures/seg-note-snap-47-left-back-to-zero.jpg)

![時間領域を越え、鍵盤上の x=263 で解放](figures/seg-note-snap-48-left-keyboard.jpg)

## 別プロセスでの再読込と終了

Producer を通常終了し、プロセスが0であることを確認して同じ実行ファイルを起動した。Barline の移動後を別コピーから開くと、Snap To の Barline にチェックがあり、D5 の Start Time は `3・1・4・0`。続けて左端が見切れた D5 の伸縮後を開くと、手動スクロール位置と伸びた右端が復元された。Start Time は `2・1・4・0`、Duration は `2・3・1・22`。再読込に使った両 SGP の SHA-256 はそれぞれ保存時点と一致する。 [Barline 再読込用](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/session/cold-barline/Project2/Segment1.sgp) · [画面端の再読込用](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/session/cold-edge/Project2/Segment1.sgp)

![通常終了のあと別プロセスで起動](figures/seg-note-snap-49-restarted.jpg)

![別プロセスで Barline の移動後を開く](figures/seg-note-snap-50-reopened-barline.jpg)

![Snap To の Barline チェックが復元](figures/seg-note-snap-51-reopened-snap.jpg)

![D5 の Start Time 3・1・4・0](figures/seg-note-snap-52-reopened-barline-properties.jpg)

![横スクロール位置と右端が伸びた D5 を復元](figures/seg-note-snap-53-reopened-edge.jpg)

![D5 の Start 2・1・4・0、Duration 2・3・1・22](figures/seg-note-snap-54-reopened-edge-properties.jpg)

Project を閉じ、View のチェック4項目を確認。Producer は応答する1プロセス。後続試験で左右伸縮・移動の解放処理前と後、および短いドラッグを右端と縦端で比較した。左ボタンを押し続けたときの自動スクロール、上下ドラッグ・修飾キーによる複製は追試に残す。 [確定前の描画と境界](seg-07-08-drag-viewport.md)別の専用コピーで Edit Velocity と Quantize の適用範囲と保存値を比較した。 [複数ノートの Edit Velocity と Quantize](seg-07-note-batch-edits.md) · [実行記録](../../../work/original-gui/SEG-07-note-snap-viewport/20261115T063407403Z/run.json) · [調査計画](README.md)

![終了時の View の4つのチェック](figures/seg-note-snap-55-final-view.jpg)

![Project を閉じた待機画面](figures/seg-note-snap-56-final-idle.jpg)
