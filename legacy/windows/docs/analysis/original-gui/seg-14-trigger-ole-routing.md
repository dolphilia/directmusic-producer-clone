# SEG-14　Segment Trigger の OLE ドラッグと Sequence のノート追加

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900、Windows 11 25H2、96 DPI。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。親ウィンドウは1166 × 352 px。図中の太い矢印と青い光は撮影ツールの位置表示。 [調査計画](README.md) · [直前の Ctrl・Shift ドラッグ調査](seg-14-trigger-modifier-gestures.md)

15回すべてで同じ凍結 Project を複製した。親は4小節、4/4、100 BPM の **BGDawn**。**SSBird** は所属拍2:2、Start Time **2:2:300**（4140 clocks）、**accordion (Heartland)** は所属拍3:2、Start Time **3:2:300**（7212 clocks）。Sequence は Oboe、元のノートは2件。座標は親ウィンドウ左上からの px。 [条件と入力ハッシュ](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/fixture.json)

## Sequence に下ろす操作と保存された音

SSBird をクリックし、accordion の所属拍の文字 `(620, 198)` を起点に、下の Sequence の y=258 へドラッグした。Ctrl 条件ではマウスメッセージの `MK_CONTROL` を指定。両 Trigger の保存時刻は7回とも入力と一致した。

| 解放点 | 修飾条件と結果 | OLE の観測 | SGP |
| --- | --- | --- | --- |
| `(750, 258)` | Ctrl。Sequence の音数は2件 | OLE に入り、入り口の効果は None。Drop の呼び出しなし | [S-Near](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/S-Near.sgp) |
| `(750, 258)` | Ctrl。同じ座標で再試行し、長さ **2853 clocks** の音を追加 | 左ボタン解放をマウスメッセージで観測 | [S-Near2](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/S-Near2.sgp) |
| `(808, 258)` | Ctrl。長さ **4041 clocks** の音を追加。2回と前回の保存が同じ SHA-256 | 同上。1回で解放待ちのフレームも採取 | [S-Ctrl1](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/S-Ctrl1.sgp) · [S-Ctrl2](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/S-Ctrl2.sgp) |
| `(850, 258)` | Ctrl。長さ **4901 clocks** の音を2回とも追加 | 左ボタン解放をマウスメッセージで観測 | [S-Far](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/S-Far.sgp) · [S-Far2](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/S-Far2.sgp) |
| `(808, 258)` | 修飾なし。Sequence の音数は2件 | 左ボタン解放をマウスメッセージで観測 | [S-Plain](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/S-Plain.sgp) |

追加された5件はすべて **MIDI 72（画面上の C6）、Velocity 100、PChannel 0、Offset 0**。開始は accordion の所属拍の先頭 **6912 clocks（3:2）**。accordion 自体の Start Time はその300 clocks後。右へ58 px 動かした比較では長さが1188 clocks増え、次の42 pxでさらに860 clocks増えた。元の Sequence の2ノートも全保存に含まれる。

同じ起点・解放点と入力の `(750, 258)` で、OLE が始まる回とノートが追加される回を記録できた。解放座標だけで両者を区別できない。OLE が始まった回は Sequence への `DragEnter` が None を返し、その後は `DragLeave` が呼ばれた。ノートが増えた回はいずれも、同じ操作中の `DoDragDrop` を観測せずに `WM_LBUTTONUP` を採取した。 [メッセージと OLE 呼び出し](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/app/drag-events.csv)

![開始前。Segment Trigger の SSBird が選択され、下に Oboe の Sequence が開いている](figures/trigger-ole-01-sequence-before.jpg)

![解放メッセージの配送前。Segment Trigger の選択が見える状態でステータスバーに Note 00:05.400 が出ている](figures/trigger-ole-02-sequence-release-pending.jpg)

![解放処理後。Sequence が淡い黄色になり Note 00:05.400 が表示された](figures/trigger-ole-03-sequence-after.jpg)

![手前の解放点で OLE に入った回。SSBird と accordion のラベルが選択され、保存ノートは2件](figures/trigger-ole-04-near-ole.jpg)

![手前の同じ解放点でノートが増えた回。同じ座標にポインターがあり、ステータスバーに Note が出ている](figures/trigger-ole-05-near-note.jpg)

![遠い解放点でノートが増えた回。保存上の開始位置は同じで長くなった](figures/trigger-ole-06-far-note.jpg)

![同じ Sequence へ修飾なしで解放した比較](figures/trigger-ole-07-sequence-plain.jpg)

### 保存を開き直して C6 を表示

`S-Ctrl2` を閉じてから同じ Project を開き直した。Oboe 左側の縦スクロール上矢印 `(265, 250)` を6回押すと、鍵盤に **C 6** が見え、右のグリッドに青いノートが表示された。矩形をクリックすると赤くなり、F11 で **Sequence Properties** が出る。MIDI Note **C 6**、Velocity **100**。Bar / Beat / Grid / Tick の順で Start Time は **3 / 2 / 1 / 0**、End Time は **4 / 3 / 2 / 9**。表示を確認したあとの作業ファイルと撮影直前の保存のハッシュも一致した。 [S-Ctrl2](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/S-Ctrl2.sgp) · [Properties の読み取り記録](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/captures/S-Ctrl2-note-properties-a11y.json)

![保存を開き直して鍵盤を上へスクロールした状態。C6の行に長い青いノート](figures/trigger-ole-08-note-reopened.jpg)

![再読込した C6 の矩形をクリックすると赤くなる](figures/trigger-ole-09-note-selected.jpg)

![追加ノートの Sequence Properties。C6、Velocity 100、開始と終了の各欄](figures/trigger-ole-10-note-properties.jpg)

## Segment Trigger 内で OLE に渡るキーと効果

解放先は同じストリップの空の第4小節第3拍 `(808, 198)`。8回とも `DoDragDrop` に許可効果として Copy と Move の両方（3）が渡った。下表の `DragEnter` は対象に入った時点で返った候補、最終効果は `DoDragDrop` の出力欄。画面上の選択と保存の移動を併せて確認した。

| 起点と事前選択 | マウスメッセージのビット | OLE コールバックのビット | `DragEnter` | 最終効果と保存 |
| --- | --- | --- | --- | --- |
| accordion、SSBird を選択済み | なし | 入力値のまま | Move | None、2件とも元の時刻。 [O-Plain](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/O-Plain.sgp) |
| 同上 | Ctrl | 入力値のまま | Move | **Move**、SSBird **3:3:300**、accordion **4:3:300**。 [O-CtrlMsg](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/O-CtrlMsg.sgp) |
| 同上 | Ctrl | Ctrl | Copy | None、2件とも元の時刻。 [O-CtrlOle](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/O-CtrlOle.sgp) |
| 同上 | なし | Ctrl | Copy | None、2件とも元の時刻。 [O-CtrlTarget](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/O-CtrlTarget.sgp) |
| 同上 | Shift | 入力値のまま | Move | None、2件とも元の時刻。 [O-Shift1](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/O-Shift1.sgp) |
| 同上 | Shift | Shift | Move | None、2件とも元の時刻。 [O-ShiftOle](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/O-ShiftOle.sgp) |
| 未選択の SSBird | なし | Ctrl | Copy | None、2件とも元の時刻。 [O-MoveCtrl](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/O-MoveCtrl.sgp) |
| 同上 | なし | 入力値のまま | Move | None、2件とも元の時刻。 [O-MovePlain](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/saved/O-MovePlain.sgp) |

2件が移動した回では、OLE の `QueryContinueDrag`、`DragEnter`、`DragOver` が左ボタンのビット1を受け取った。解放後の `Drop` におけるキー値は0、最終効果は Move。保存すると2件とも5拍後にあり、間隔と Tick 300 を維持した。Ctrl を OLE 側に渡した3回は `DragEnter` の効果が Copy になり、`GiveFeedback` にも Copy が渡った。いずれも最初の `QueryContinueDrag` の時点で左ボタンのビットは0、`DragOver` は観測されず、`Drop` と `DoDragDrop` の最終効果は None。Copy が確定した保存は今回の15件にはない。 [コールバックごとのキー値と効果](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/app/drag-events.csv) · [保存値](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/measurements.json)

![修飾なしで Segment Trigger 内に解放した回。accordion が元の拍で選ばれている](figures/trigger-ole-11-ole-plain.jpg)

![マウスメッセージ側だけ Ctrl。OLE の最終効果が Move となり、SSBird と accordion の両方が移動](figures/trigger-ole-12-ole-move.jpg)

![両方に Ctrl を渡し、OLE の最終効果が None だった回。2件は元の拍](figures/trigger-ole-13-ole-copy-candidate.jpg)

![OLE コールバックだけに Ctrl を渡した回の解放後。保存時刻は元のまま](figures/trigger-ole-14-ole-ctrl-only.jpg)

![両方に Shift を渡した回。元の2件を含む選択範囲を表示](figures/trigger-ole-15-ole-shift.jpg)

## 採取方法と残る確認

診断用コピーの Segment Designer・Segment Trigger・Timeline の3ファイルはインストール済み版と同じハッシュ。コピーで `DoDragDrop` と `RegisterDragDrop` の呼び出しを記録し、指定した試行だけ `IDropSource::QueryContinueDrag` と `IDropTarget` に渡る Ctrl・Shift のビットを切り替えた。画面上のドラッグは同じツールで操作した。15条件のログでキー状態 API は Ctrl、Shift とも非押下。追試で OLE の追跡を維持し、Copy と Move が確定した保存を照合した。通常入力での確定条件は追試に残る。 [追跡中のコピー・移動確定](seg-14-ole-tracked-copy-move.md) [診断コード](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/tools/ole_probe.cpp) · [コンポーネントのハッシュ](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/tools/component-hashes.json) · [読み込んだモジュール](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/tools/loaded-modules.json) · [照合手順](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/audit_ole_routing.py)

解放前の1枚では、マウス捕捉が続いている状態で `WM_LBUTTONUP` の配送だけを約3.5秒待たせた。同じ捕捉ハンドルを保ったまま、待機開始の約3.12秒後、配送再開の約0.39秒前に撮影した。解放後の保存は待機を入れない同じ条件の保存と同一。 [撮影記録](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/captures/S-Ctrl1-release-pending.json)

調査終了時は元の原版コピー1件で Project を閉じ、x50% と View の4項目を確認した。 [復帰時のプロセス](../../../work/original-gui/SEG-14-trigger-ole-routing/20261115T223133877Z/captures/99-original-processes.json)

![終了時の View メニュー。調査用の4項目が有効](figures/trigger-ole-16-view.jpg)

