# SEG-14　Variation Choices の行選択・貼り付け・Enable

[調査計画](README.md) · [Variation Choices の最初の観察](seg-14-variation-order.md#variation-choices-の表と選択) · [同じ Part の CC と試聴](seg-14-pattern-cc-variation-audio.md) · [試験素材](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/fixture.json) · [選択行の集計](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/selection.json) · [保存と画面の照合](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/audit.json)

Functions・Root・Type・Dest の条件と、再生時の番号・MIDI の対応は別稿で照合した。 [コード条件と MIDI 出力](seg-14-variation-chord-criteria.md)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親と子のウィンドウを最大化。全景1280×752 px、行メニュー165×188 px。Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示した。座標の原点は画像の左上。青い光と黒い矢印は操作ツールの表示。

前回の PatternExtra を別の作業フォルダーへ複製した。SegmentPattern の PChannel 11 に C5 1件、CC 4件。Variations 1〜4 が有効、5〜32 が無効。Part 上の音符と疑問符 (566, 219) を押すと、別の最大化された子ウィンドウが開く。32行の各行は番号、細い行選択ボタン、**Functions、Root、Type、Dest**。番号は x=205付近、行選択ボタンは x=218、行間隔18 px。最上段は y=130、最下段は y=688。無効行は判定条件のセルに網掛けが入る。

![SegmentPattern の Part 上段。音符と疑問符のボタンが入口](figures/var-rows-01-pattern-entry.jpg)
![Variation Choices を開いた直後。1〜4が有効、5〜32は網掛け](figures/var-rows-02-initial-grid.jpg)

## 行番号・選択ボタン・ドラッグ

番号の文字をクリックした回は赤い行がなかった。右隣の細い選択ボタンをクリックすると、行の選択ボタンと条件セルが赤くなる。同じ位置を再クリックした回も選択を維持した。別の行を通常クリックすると、選択が移る。行2で **Shift+↓、Ctrl+Space、Ctrl+A** を順に入力した試行は、3回とも赤い行が2のままだった。

| 操作 | 解放後に赤かった行 |
| --- | --- |
| 最初に行1の番号そのものをクリック | なし |
| 行1の選択ボタンを押して再クリック | 1 |
| 行2の選択ボタン、続けて Shift+↓、Ctrl+Space、Ctrl+A | 各回とも2 |
| 行4のボタンから行2へ上向きにドラッグ | 2・4 |
| 行1のボタンから行3へ下向きにドラッグ | 1・3 |
| 行1から隣接する行2へドラッグ | 1・2 |
| 行3だけが選択された状態から行3→4へドラッグ | 4 |
| 直後に選択されていない行3を右クリック | 3 |

ドラッグは x=218 の開始・終了点を指定して1回ずつ行った。離れた行の間に白い行が残る場合があり、後で30・32の貼り付け先もこの方法で作れた。選択済み3から始めて4だけになった回では、選択開始をいったん行1へ移してから同じ3→4を試すと、3・4とも赤くなった。押下中のカーソルと、Shift または Ctrl を押したままのクリックは未確認。

![行1の番号をクリック。赤い行がない](figures/var-rows-03-number-click.jpg)
![番号右の細いボタンで行全体が赤くなる](figures/var-rows-04-selector-click.jpg)
![同じ行を再クリック。行1は赤いまま](figures/var-rows-05-selector-again.jpg)
![行2で Shift+↓。赤は2だけ](figures/var-rows-06-shift-down.jpg)
![Ctrl+Space と Ctrl+A の後も赤は2だけ](figures/var-rows-07-ctrl-a.jpg)
![4から2へドラッグ。2・4は赤、3は白](figures/var-rows-08-drag-up.jpg)
![1から3へドラッグ。1・3は赤、2は白](figures/var-rows-09-drag-down.jpg)
![行3が選択済みの状態から3→4。赤は4だけ](figures/var-rows-10-drag-from-selected.jpg)
![選択を行1へ移して3→4。3・4が赤い](figures/var-rows-11-drag-from-unselected.jpg)

## 行数の一致と有効・無効行への貼り付け

Functions の **I** (234, 130) をクリックして行1だけ外し、Root の **b** (709, 148) をクリックして行2だけ外した。条件ボタンが上がり、文字が灰色になる。行1の条件は 0x7FFFFFFE、行2は 0x7FBFFFFF。初期の全条件は 0x7FFFFFFF。以下ではこの2件を目印にした。 [コピー元の保存](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/source-distinct.sgp)

1. 行1・2を選び、選択済みのボタンを右クリック。**Copy Row(s)**。コピー前は **Paste Row(s)** が灰色。
2. 行3だけを選び **Paste Row(s)**。項目は有効で、実行すると **Style Designer** が行数一致を求める警告を出した。**OK** で戻る。警告後の SGP はコピー元設定を保存した時点と全バイト一致。
3. 行3・4を選んで **Paste Row(s)**。上から、行3は I がオフ、行4は b がオフ。赤い行選択が消えた。
4. 無効だった行5・6にも2行ずつ貼り付ける。網掛けが消え、行5と行6に同じ2パターンが入る。保存の無効ビットは 0xFFFFFFF0 から 0xFFFFFFC0。

![行1の Functions の I を外す](figures/var-rows-12-source-I-off.jpg)
![行2の Root の b を外す](figures/var-rows-13-source-b-off.jpg)
![行1・2を並べて選択](figures/var-rows-14-source-pair.jpg)
![コピー前の右クリックメニュー。Copy Row(s) は有効、Paste Row(s) は灰色](figures/var-rows-15-copy-menu.jpg)
![コピー後は1行だけ選んだ状態でも Paste Row(s) が有効](figures/var-rows-16-paste-menu-enabled.jpg)
![コピー元と選択行の数をそろえるよう警告](figures/var-rows-17-count-warning.jpg)
![行3・4へ貼り付け。行3の I、行4の b が外れる](figures/var-rows-18-paste-enabled.jpg)
![網掛けだった5・6を選択](figures/var-rows-19-select-disabled-pair.jpg)
![貼り付けで行5・6が有効になる](figures/var-rows-20-paste-disabled-destinations.jpg)

## 途中の行を飛ばす貼り付けとキーの反応

行2→1の上向きドラッグでコピー元1・2を選び、右クリックメニューでコピーした。行32→30の上向きドラッグで30・32だけを選んだ。**Ctrl+V** 後の画面は30・32が選択されたまま網掛け。保存しても貼り付け前と同じだった。同じ2行を選んだまま右クリックメニューから **Paste Row(s)** を実行すると、30は I がオフ、32は b がオフの設定に変わった。間の31は網掛けのまま。2つの上向きドラッグで選択しても、今回の割り当ては行番号の小さい順だった。

**Ctrl+C** は、直前にメニューで2行をコピーした状態から別に試した。行7を単独選択して Ctrl+C。行3だけを選んで右クリックメニューから貼り付けると、行数の警告が出た。行7を選んでメニューでコピーし直した回は、同じ行3へのメニュー貼り付けが通った。Edit メニューの **Copy Row(s) / Ctrl+C、Paste Row(s) / Ctrl+V** は行選択中に黒く表示された。メニュー経由で貼り付けた直後、同じ Edit メニューで **Undo** と **Redo** は灰色だった。

離れた2行への貼り付け直後に Ctrl+S を押した時点の採取では、ディスクに反映された変更を確認できなかった。次の行数警告を閉じて保存した版に30・32の変更が入っていた。後半の Enable・Disable は **File > Save SegmentPattern.sgp** を選び、保存後のファイルを採取した。 [Ctrl+V 後の保存](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/ctrl-v-only.sgp) · [メニューで30・32に貼り付けた後の確認保存](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/ctrl-c-only.sgp)

![Edit メニューには Copy Row(s) / Ctrl+C と Paste Row(s) / Ctrl+V](figures/var-rows-21-edit-accelerators.jpg)
![行2から1へ上向きドラッグ。両方をコピー](figures/var-rows-22-copy-reverse-order.jpg)
![32から30へドラッグ。31を飛ばして選ぶ](figures/var-rows-23-bottom-destinations.jpg)
![Ctrl+V の後。選択は残り、30・32の条件は網掛け](figures/var-rows-24-key-paste-unchanged.jpg)
![同じ選択でメニューから貼り付け。30・32が有効、31は網掛け](figures/var-rows-25-menu-paste-applied.jpg)
![メニューで貼り付けた直後。Undo と Redo は灰色](figures/var-rows-26-edit-history-disabled.jpg)
![Ctrl+C を試したコピー元は無効な7の1行](figures/var-rows-27-key-copy-single.jpg)
![行3だけへの貼り付けで行数警告。先行する2行コピーの状態と整合](figures/var-rows-28-key-copy-mismatch.jpg)

## 無効行をコピーした場合と Enable の復帰値

無効な行7をメニューでコピーし、I を外していた行3に1行分を貼り付けると、行3も網掛けになった。保存では行3の無効ビットが立ち、条件は無効状態の 0x20000000。メニューから **Enable** すると行3の条件は既定の全条件 0x7FFFFFFF になった。貼り付け前の I オフは復元しなかった。 [無効行を貼り付けた保存](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/disabled-source-menu.sgp) · [行3の Enable 後](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/reenable-copied-disabled.sgp)

個別の設定を持つ30・32を選び **Disable**。両行が網掛けになる。両行の条件と、無効行に関する保存欄は 0x20000000 だった。Project と原版コピーを閉じた。原版・コピーとも0プロセスを確認した後、同じ EXE を1件起動。起動時は作業画面が開き、開始を妨げるダイアログは見えなかった。再読込して Variation Choices を開くと30・32の網掛けを再現した。両行を **Enable** して保存すると、どちらも既定の全条件が入った。

再起動の影響を確かめるため、同じプロセスで30の I と32の b を再び外し、その状態を保存した。Disable から Enable の間には保存も Project の閉鎖も挟まなかった。両方を有効に戻して保存すると、30・32はこの回も全条件になった。 [別起動前の Disable 保存](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/sparse-disabled.sgp) · [別起動後の Enable 保存](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/cold-sparse-enabled.sgp) · [同一プロセスの変更前](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/warm-distinct.sgp) · [同一プロセスの Enable 後](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/warm-enabled.sgp)

| 保存状態 | 無効ビット | 行3 | 行5 | 行6 | 行30 | 行32 |
| --- | --- | --- | --- | --- | --- | --- |
| [固定入力](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/inputs/PatternExtra/SegmentPattern.sgp) | 0xFFFFFFF0 | 0x7FFFFFFF | 0x20000000 | 0x20000000 | 0x20000000 | 0x20000000 |
| [行1・2を編集](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/source-distinct.sgp) | 0xFFFFFFF0 | 0x7FFFFFFF | 0x20000000 | 0x20000000 | 0x20000000 | 0x20000000 |
| [行3・4へ貼り付け](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/paste-active.sgp) | 0xFFFFFFF0 | 0x7FFFFFFE | 0x20000000 | 0x20000000 | 0x20000000 | 0x20000000 |
| [無効だった行5・6へ貼り付け](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/paste-disabled.sgp) | 0xFFFFFFC0 | 0x7FFFFFFE | 0x7FFFFFFE | 0x7FBFFFFF | 0x20000000 | 0x20000000 |
| [Ctrl+V の後](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/ctrl-v-only.sgp) | 0xFFFFFFC0 | 0x7FFFFFFE | 0x7FFFFFFE | 0x7FBFFFFF | 0x20000000 | 0x20000000 |
| [行30・32にメニューで貼り付け](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/ctrl-c-only.sgp) | 0x5FFFFFC0 | 0x7FFFFFFE | 0x7FFFFFFE | 0x7FBFFFFF | 0x7FFFFFFE | 0x7FBFFFFF |
| [無効行7を行3へ貼り付け](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/disabled-source-menu.sgp) | 0x5FFFFFC4 | 0x20000000 | 0x7FFFFFFE | 0x7FBFFFFF | 0x7FFFFFFE | 0x7FBFFFFF |
| [行3を Enable](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/reenable-copied-disabled.sgp) | 0x5FFFFFC0 | 0x7FFFFFFF | 0x7FFFFFFE | 0x7FBFFFFF | 0x7FFFFFFE | 0x7FBFFFFF |
| [行30・32を Disable](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/sparse-disabled.sgp) | 0xFFFFFFC0 | 0x7FFFFFFF | 0x7FFFFFFE | 0x7FBFFFFF | 0x20000000 | 0x20000000 |
| [別起動後に行30・32を Enable](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/cold-sparse-enabled.sgp) | 0x5FFFFFC0 | 0x7FFFFFFF | 0x7FFFFFFE | 0x7FBFFFFF | 0x7FFFFFFF | 0x7FFFFFFF |
| [同じ起動の対照で行30・32を編集](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/warm-distinct.sgp) | 0x5FFFFFC0 | 0x7FFFFFFF | 0x7FFFFFFE | 0x7FBFFFFF | 0x7FFFFFFE | 0x7FBFFFFF |
| [同じ起動で行30・32を Disable、Enable](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/saved/warm-enabled.sgp) | 0x5FFFFFC0 | 0x7FFFFFFF | 0x7FFFFFFE | 0x7FBFFFFF | 0x7FFFFFFF | 0x7FFFFFFF |

![無効な行7も細い選択ボタンで選べる](figures/var-rows-29-select-disabled-source.jpg)
![行7を貼り付けると有効だった行3が網掛けになる](figures/var-rows-30-paste-disables-active.jpg)
![行3を Enable すると既定の全条件になる](figures/var-rows-31-enable-row-three.jpg)
![特定の条件を持つ30・32だけを選ぶ](figures/var-rows-32-select-two-to-disable.jpg)
![Disable 後。30・32が網掛け](figures/var-rows-33-disable-bottom.jpg)
![新しいプロセスで起動。Project 未読込、ダイアログなし](figures/var-rows-34-restart-idle.jpg)
![別起動で同じ表を開くと30・32が網掛け](figures/var-rows-35-reopened-disabled.jpg)
![別起動後に Enable。30・32とも全条件になった](figures/var-rows-36-reopened-enabled.jpg)
![同じプロセスの対照。30の I と32の b を外す](figures/var-rows-37-same-process-custom.jpg)
![同じプロセスの対照。Disable 後の網掛け](figures/var-rows-38-same-process-disabled.jpg)
![保存を挟まず Enable。どちらも全条件になる](figures/var-rows-39-same-process-enabled.jpg)

## Part のイベントと終了時の状態

Variation Choices の子ウィンドウを右上の × で閉じると Segment エディターへ戻る。新たに有効にした5をダブルクリックすると長い C5 と CC が表示から外れた。1へ戻すとC5が青く描かれる。固定入力と15点の採取 SGP で、ノートの所属 0xF、CC のレコード、Part の識別子を照合した。実際に行条件を変更した10状態の Part GUID はそれぞれ異なり、参照先も各保存の Part GUID と一致した。行貼り付け後もノートと CC のイベントは全件一致した。

赤い行の集計は、各画像のセル中央付近にある赤色画素から求めた。キー入力と撮影時刻、保存ファイル、再起動前後のウィンドウ、掲載 JPEG と撮影原本の一致を照合した。Project を閉じ、調査用の4項目を表示した原版コピー1プロセスで終了。通常の条件セル入力は後続の試験で、縦横のドラッグと保存、再読込まで照合した。修飾キーを保持したクリックは追試範囲。 [条件ボタンとドラッグ](seg-14-variation-choice-cells.md)別文書間の貼り付けと IMA の組み合わせは別稿で照合した。 [別 Segment への貼り付けと IMA](seg-14-variation-cross-document.md) [原版ヘルプの Variation Choices](../../../../../work/analysis/help/htm/variationchoiceswindow.htm) · [実行記録](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/run.json) · [画像対応表](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/published-figures.json) · [照合コード](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/audit_rows.py) · [最後のウィンドウ一覧](../../../work/original-gui/SEG-14-variation-choices-rows/20261115T083718779Z/captures/final-windows-verified.json)

![表を閉じた後の Part。1の C5 が見える](figures/var-rows-40-part-before-five.jpg)
![貼り付けで有効になった5だけを表示。長い C5 と CC は隠れる](figures/var-rows-41-part-five.jpg)
![1を表示すると従来のノートが戻る](figures/var-rows-42-part-back-to-one.jpg)
![View のチェックは4項目](figures/var-rows-43-minimal-view.jpg)
![Project を閉じた停止状態](figures/var-rows-44-closed-project.jpg)

