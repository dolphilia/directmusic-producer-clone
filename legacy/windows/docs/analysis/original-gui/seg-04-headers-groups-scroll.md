# SEG-04 複数グループのトラックヘッダー、開閉とスクロール

2026-11-15。DirectMusic Producer 5.3.0.900 の作業コピーで、10トラックを持つ Segment のヘッダーを調べた。Project Tree の仕切りは左右に動かせた。トラック名の列幅、個別の行高、行の順序は、今回試した境界ドラッグでは変わらなかった。**Track Group Assignment** で Lead のグループを変えると、その場で上下順が変わった。 [最初の2トラックでの比較](seg-04-track-headers.md) · [横ズームとスクロール](seg-02-03-viewport.md)

掲載37枚。最大化時は1280×752 px、通常時は946×536 px、狭幅の試行は720×531 px。座標は取得画像の左上を原点とした。青い光と大きな黒い矢印は操作ツールの表示。Project Tree の仕切りで確認した小さな左右矢印は原版上のポインター。 [試料・原版のハッシュ](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/run.json) · [試料生成コード](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/prepare_fixture.py) · [画像の取得元とハッシュ](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/published-figures.json)

## ヘッダーの順序と省略

同じ `DenseStrips.sgp` を Windows の 100% と 125% で開き、Tree の仕切りとトラック名の内側境界をそれぞれドラッグした。 [表示スケールの比較](seg-03-04-display-scale.md)

調査用 `DenseStrips.sgp` は1/4の7小節。別試験の Pattern と Sequence を複製し、Tempo・TimeSig・Chords・Marker・Bands を含めた。ファイルの最初に Group 9 の Sequence を置いたが、原版では下表の順序で表示され、最初に保存した設計ファイルのトラック順も同じになった。ヘッダーは左側の薄紫の欄で、黒い太字。選択した行の時間領域に薄黄色が出る。

| 上から | グループ | ヘッダーの内容 |
| ---: | --- | --- |
| 1 | 1〜32 | `1-32: Tempo` |
| 2 | 1、4、9 | `1, 4, 9: TimeSig` |
| 3 | 1 | Chords。調査幅では Key の途中まで表示 |
| 4 | 1 | `1: 1 (1): Guide` |
| 5 | 1、3、9 | `1, 3, 9: Marker` |
| 6 | 4 | Pattern。接頭部は `4: 11 (11):` |
| 7 | 4 | `4: 3 (3): Lead` |
| 8 | 4 | Harmony。接頭部は `4: 7 (7):` |
| 9 | 4 | `4: Bands` |
| 10 | 9 | `9: 13 (13): LongSequenceGroupNinePChannelThirteen`。画面上は名前の途中で切れる |

Sequence と Pattern の接頭部の先頭はグループ。2つ目の数字は Properties の PChannel と一致した。この試料では括弧内も同じ数字を表示した。長いラベルは右境界で切り取られ、例示の行には省略記号が付かなかった。F11 の Part タブにも固定幅の Name 入力欄があり、見えている文字は名前の一部。アクセシビリティと保存値で全文を照合した。 [Name 欄から読んだ値](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/captures/43-long-name-field.txt) · [初期保存ファイル](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/inputs/TrackHeaders/DenseStrips.sgp)

![初回表示。Tempo、TimeSig、Chords の下に Guide。展開した Guide と Pattern のため、下方のグループは縦スクロールで見える。](figures/seg-header-01-initial.jpg)

*図1 初回表示。Tempo、TimeSig、Chords の下に Guide。展開した Guide と Pattern のため、下方のグループは縦スクロールで見える。*

![楽譜の5行を折りたたんだ全10トラック。左のラベルと右の時間領域が1組ずつ並ぶ。](figures/seg-header-02-all-rows.jpg)

*図2 楽譜の5行を折りたたんだ全10トラック。左のラベルと右の時間領域が1組ずつ並ぶ。*

![Group 9 の長いラベルは Long の付近で切れる。約1秒のホバーではツールチップは出なかった。](figures/seg-header-03-long-label-hover.jpg)

*図3 Group 9 の長いラベルは Long の付近で切れる。約1秒のホバーではツールチップは出なかった。*

![Group 9 の行を選んで F11。Sequence Track Properties の Part が PChannel 13 と Name を示す。](figures/seg-header-04-long-name-properties.jpg)

*図4 Group 9 の行を選んで F11。Sequence Track Properties の Part が PChannel 13 と Name を示す。*

## 仕切りと行の境界

| 試した位置と操作 | 画面に出た変化 |
| --- | --- |
| Project Tree の右端 `(180, 345)` から `(280, 345)` | ホバーで左右矢印。ドラッグ後にエディター左線が x190→288、ラベルと時間領域の境界が x272→370。両状態とも列幅は約82 px |
| 拡幅後の TimeSig ラベル右端 `(370, 175)` から `(480, 175)` | ホバーで矢印表示。TimeSig の選択色が変わり、列境界 x370 と各行の高さは維持 |
| Guide の鍵盤側の下端 `(219, 405)` から `(219, 462)` | Pattern の行に選択色。Guide の下線 y405 と CC の下線 y427 は維持 |
| 同じ下端の時間領域側 `(602, 405)` から `(602, 472)` | ホバーで矢印表示。赤い位置線が移り、行高は維持 |
| 折りたたんだ Harmony のラベル `(219, 301)` から Lead の近く `(219, 275)` | Lead の選択色が変わり、同じ Group 4 内の順序は維持 |
| Group 9 のラベル `(225, 345)` から Chords の近く `(225, 199)` | Chords が選択され、全10トラックの順序は維持 |

行の下線は時間領域の右側で画像の暗い画素列を測った。黒い下線が2 pxの箇所は上側の座標を表に使った。ドラッグは開始点と離した後の結果を比較し、押下中の途中フレームは今回未採取。 [画素測定コード](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/measure_layout.ps1) · [画像の寸法と境界座標](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/layout-measurements.json)

![Project Tree と子エディターの間。青い強調の左に本来の左右矢印が見える。](figures/seg-header-05-tree-splitter-hover.jpg)

*図5 Project Tree と子エディターの間。青い強調の左に本来の左右矢印が見える。*

![外側の仕切りを右へ動かした結果。子エディターと小節の開始が右へ移動。](figures/seg-header-06-tree-splitter-wide.jpg)

*図6 外側の仕切りを右へ動かした結果。子エディターと小節の開始が右へ移動。*

![拡幅後の TimeSig ラベル右端。ポインターは矢印のまま。](figures/seg-header-07-inner-divider-hover.jpg)

*図7 拡幅後の TimeSig ラベル右端。ポインターは矢印のまま。*

![TimeSig の右端をドラッグした後。時間領域の先頭が薄黄色に変わる。](figures/seg-header-08-inner-divider-dragged.jpg)

*図8 TimeSig の右端をドラッグした後。時間領域の先頭が薄黄色に変わる。*

![Guide の鍵盤下端から下へドラッグした後。Pattern が薄黄色になり、行の境界は同じ位置。](figures/seg-header-09-keyboard-lower-edge.jpg)

*図9 Guide の鍵盤下端から下へドラッグした後。Pattern が薄黄色になり、行の境界は同じ位置。*

![時間領域側のピアノロール下端でも矢印表示。](figures/seg-header-10-roll-lower-hover.jpg)

*図10 時間領域側のピアノロール下端でも矢印表示。*

![時間領域側の同じ境界をドラッグした後。赤い位置線が移るが、CC と Marker の位置は同じ。](figures/seg-header-11-roll-lower-edge-dragged.jpg)

*図11 時間領域側の同じ境界をドラッグした後。赤い位置線が移るが、CC と Marker の位置は同じ。*

![Harmony から Lead へドラッグ。選択色が Lead に移り、Lead は Harmony より上に残る。](figures/seg-header-12-same-group-drag.jpg)

*図12 Harmony から Lead へドラッグ。選択色が Lead に移り、Lead は Harmony より上に残る。*

![Group 9 のラベルから上へドラッグ。Chords が薄黄色になり、Group 9 は下端に残る。](figures/seg-header-13-cross-group-drag.jpg)

*図13 Group 9 のラベルから上へドラッグ。Chords が薄黄色になり、Group 9 は下端に残る。*

## 開閉ボタンと表示形式

Sequence と Pattern は、時間領域側の本体終端付近に小さな四角い開閉ボタンを持つ。展開時は横線があり、折りたたむと内側に小さな四角が見える。Guide の CC を含む全高は約224 pxから22 pxに縮み、Pattern の全高は約241 pxから22 pxに縮んだ。折りたたんだ行には、音の位置を示す短い青線が残る。Pattern の灰色の前後領域は折りたたんだ行にも残り、開閉ボタンは本体の終端付近にある。TimeSig と Marker の行はこの操作では上下位置だけが変わった。

Sequence ヘッダーの右クリックメニューには **Views → Piano Roll / Hybrid Notation**、**Zoom In / Zoom Out** がある。Guide で **Hybrid Notation** を選ぶと、鍵盤欄が五線と音部記号に変わった。同じ行の下線は y405 のまま。**H** でピアノロールへ戻った。折りたたみと再展開は各行で独立し、Guide と Pattern を展開したまま Lead と Harmony を1行にできた。

![Sequence ヘッダーの右クリックから Views を展開。Piano Roll にチェックがある。](figures/seg-header-14-sequence-views.jpg)

*図14 Sequence ヘッダーの右クリックから Views を展開。Piano Roll にチェックがある。*

![Hybrid Notation にすると鍵盤が音部記号と五線へ変わり、ノートの前に臨時記号が出る。](figures/seg-header-15-hybrid-view.jpg)

*図15 Hybrid Notation にすると鍵盤が音部記号と五線へ変わり、ノートの前に臨時記号が出る。*

![H を押すと Piano Roll に戻る。下端の CC は同じ高さに残る。](figures/seg-header-16-piano-restored.jpg)

*図16 H を押すと Piano Roll に戻る。下端の CC は同じ高さに残る。*

![Guide を折りたたむと、鍵盤と CC が隠れ、圧縮された青いノート線と四角の開閉ボタンが残る。](figures/seg-header-17-sequence-collapsed.jpg)

*図17 Guide を折りたたむと、鍵盤と CC が隠れ、圧縮された青いノート線と四角の開閉ボタンが残る。*

![Pattern を折りたたむと Variation、Var Switch Point、CC が隠れる。追加小節を含む1行が残る。](figures/seg-header-18-pattern-collapsed.jpg)

*図18 Pattern を折りたたむと Variation、Var Switch Point、CC が隠れる。追加小節を含む1行が残る。*

![Guide を再展開。他の折りたたみ状態は変わらない。](figures/seg-header-19-guide-open-alone.jpg)

*図19 Guide を再展開。他の折りたたみ状態は変わらない。*

![Pattern も再展開。Guide と Pattern の鍵盤、下方の Lead の1行表示が同時に見える。](figures/seg-header-20-pattern-open-with-guide.jpg)

*図20 Pattern も再展開。Guide と Pattern の鍵盤、下方の Lead の1行表示が同時に見える。*

## グループの変更を使った並べ替え

Lead のヘッダーを選択し、**F11 → Sequence Track Properties → Track Group Assignment** を開く。ここは単一選択のコンボで、同時に1グループのみを割り当てる旨が表示される。コンボを開いて上矢印を押すと4→3が即時反映され、コンボが閉じた。開き直してもう一度上矢印を押すと3→2になり、Lead は Group 4 の Pattern より上に移った。PChannel 3、名前とノート列は保存前後で一致した。

Marker ヘッダーを選ぶと、開いたままの Properties が **Marker Track Properties** に切り替わる。1〜32 のチェックボックスのうち1・3・9がオン。2を加えると `1, 3, 9: Marker` が `1-3, 9: Marker` に変わった。連続する1〜3は範囲で表示され、離れた9はコンマに続く。保存した `trkh` のグループマスクは Lead が `0x00000008 → 0x00000002`、Marker が `0x00000105 → 0x00000107`。 [グループ変更後の .sgp](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/captures/59-saved-group-assignments-DenseStrips.sgp)

![Group 4 の Lead。Track Group Assignment は単一選択のコンボ。](figures/seg-header-21-lead-group-four.jpg)

*図21 Group 4 の Lead。Track Group Assignment は単一選択のコンボ。*

![コンボを展開。現在値の4から下に候補が並ぶ。](figures/seg-header-22-lead-group-list.jpg)

*図22 コンボを展開。現在値の4から下に候補が並ぶ。*

![Group 2 にすると Lead が Pattern より上へ移り、ラベルが 2: 3 (3): Lead になる。](figures/seg-header-23-lead-group-two.jpg)

*図23 Group 2 にすると Lead が Pattern より上へ移り、ラベルが 2: 3 (3): Lead になる。*

![Marker ヘッダーをクリックすると同じ Properties が切り替わり、1〜32 のチェックボックスが出る。](figures/seg-header-24-marker-group-checkboxes.jpg)

*図24 Marker ヘッダーをクリックすると同じ Properties が切り替わり、1〜32 のチェックボックスが出る。*

![Group 2 を追加。左の Marker ラベルが 1-3, 9: Marker に変わる。](figures/seg-header-25-marker-group-range.jpg)

*図25 Group 2 を追加。左の Marker ラベルが 1-3, 9: Marker に変わる。*

## スクロールする部分と固定される部分

- Guide の鍵盤欄の下矢印と、Guide のピアノロール上でのホイールは、Guide の音高表示を移動した。ノートと鍵盤が上下に移り、同じ行の上下境界と Pattern の鍵盤位置は維持された。
- Timeline 右端の下矢印を1回押すと、トラックのラベルと時間領域が一緒に19 px上へ移動した。つまみを末尾へドラッグした状態では94 px移動し、Tempo、TimeSig、Chords、Guide の上部がルーラーの背後に隠れた。小節ルーラーは y105〜138 に固定され、Project Tree、ツールバー、下の Status Bar も固定。
- 通常サイズと狭い幅の間で、左のラベル列は約82 pxを維持した。720 px幅では、本体終端が見えていない状態でも、展開・折りたたみのボタンが視野の右端付近に出た。横スクロールして本体終端が見えるとボタンはその近くに移った。左のラベル・鍵盤と、表示中の Pattern の Variation ボタン列は横スクロール中も同じ x 位置にあった。通常時の946×536 pxに戻してから最大化へ復帰した。

![Guide の鍵盤下矢印を3回クリックした後。C5 とノートが同じ行の中で上へ移る。](figures/seg-header-26-keyboard-scroll.jpg)

*図26 Guide の鍵盤下矢印を3回クリックした後。C5 とノートが同じ行の中で上へ移る。*

![Guide のロール上のホイール操作後。Guide には C4 が見え、Pattern の C6 と行位置は変わらない。](figures/seg-header-27-piano-wheel.jpg)

*図27 Guide のロール上のホイール操作後。Guide には C4 が見え、Pattern の C6 と行位置は変わらない。*

![Timeline 右端の下矢印を1回押した状態。Tempo がルーラー直下にほぼ隠れる。](figures/seg-header-28-timeline-one-step.jpg)

*図28 Timeline 右端の下矢印を1回押した状態。Tempo がルーラー直下にほぼ隠れる。*

![つまみを末尾まで移した状態。Guide の名前が隠れ、下端に Group 9 が現れる。](figures/seg-header-29-timeline-bottom.jpg)

*図29 つまみを末尾まで移した状態。Guide の名前が隠れ、下端に Group 9 が現れる。*

![通常サイズ946×536 px。右下のサイズグリップと切り詰められた縦表示。](figures/seg-header-30-normal-window.jpg)

*図30 通常サイズ946×536 px。右下のサイズグリップと切り詰められた縦表示。*

![720×531 px の狭い状態。開閉ボタンは見えている時間領域の右側に寄る。](figures/seg-header-31-narrow-window.jpg)

*図31 720×531 px の狭い状態。開閉ボタンは見えている時間領域の右側に寄る。*

![狭い状態で横スクロール。小節2の付近から見え、行末のボタンも本体終端の移動に追従する。](figures/seg-header-32-narrow-scrolled.jpg)

*図32 狭い状態で横スクロール。小節2の付近から見え、行末のボタンも本体終端の移動に追従する。*

## 保存と再表示

全パートを折りたたんだ保存と、Guide・Pattern だけを展開して末尾へスクロールした保存を比較した。Sequence の `psql/psqc` 先頭 DWORD と Pattern の `pprl/pprc` のオフセット32は、確認したファイルでは折りたたみが1、展開が0。Guide の `psqc` オフセット4は音高表示を移す前の保存で637、移動後で726。全体の縦スクロールは `sgdl/segd` のオフセット88が0から94に変わった。トラックのノート列と Marker の内容は凍結試料から維持された。 [すべて折りたたんだ .sgp](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/captures/46-saved-collapsed-DenseStrips.sgp) · [混在表示の .sgp](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/captures/69-saved-mixed-bottom-DenseStrips.sgp) · [保存ファイルの照合](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/audit.json) · [照合コード](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/audit.py)

子ウィンドウの右上の×を押して閉じ、すでに読み込まれているファイルの **DenseStrips 論理ノード**をダブルクリックすると同じプロセスで開けた。このときファイル行のダブルクリックはツリーの折りたたみになった。展開状態、94 pxの縦スクロール、Guide の音高位置は戻り、赤い位置線と Offset は先頭に戻った。本体を終了し、保存確認で **Yes** を選んだ後に原版が0件になることを確認。同じコピーを起動し直すと Project が自動で開き、DenseStrips を開いた直後も同じ状態を確認できた。 [終了時のウィンドウ0件の記録](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/captures/78-exit-after-saving.json)

この試験では単独の子エディターを閉じ、Project を閉じて終了した。最後は Project が空の原版1件で、**Project Tree、Standard Toolbar、Status Bar、Transport Controls** を表示。今回の座標以外に個別高さを変える入口があるかと、高 DPI での境界寸法は未確認。 [最終プロセス](../../../work/original-gui/SEG-04-track-headers/20261115T020259180221Z/captures/106-final-process.json)

![保存した混在状態。Guide と Pattern が展開され、赤線は第5小節内にある。](figures/seg-header-33-mixed-views-saved.jpg)

*図33 保存した混在状態。Guide と Pattern が展開され、赤線は第5小節内にある。*

![同じプロセスで論理ノードを開き直した状態。展開、縦位置、音高位置が戻り、赤線は第1小節先頭に戻る。](figures/seg-header-34-child-reopened.jpg)

*図34 同じプロセスで論理ノードを開き直した状態。展開、縦位置、音高位置が戻り、赤線は第1小節先頭に戻る。*

![子エディターを開き直した後の本体終了時。作業用 Segment の保存を確認された。](figures/seg-header-35-save-on-program-exit.jpg)

*図35 子エディターを開き直した後の本体終了時。作業用 Segment の保存を確認された。*

![別プロセスで開いた直後。同じ縦位置と展開状態が復元された。](figures/seg-header-36-reopened-separate-process.jpg)

*図36 別プロセスで開いた直後。同じ縦位置と展開状態が復元された。*

![Project を閉じた後の View。指定の4項目がオン。](figures/seg-header-37-final-view.jpg)

*図37 Project を閉じた後の View。指定の4項目がオン。*
