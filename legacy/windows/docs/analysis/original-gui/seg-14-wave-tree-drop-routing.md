# SEG-14　Wave Track の Project Tree ドロップと OLE の追跡

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900、Windows 11 25H2、96 DPI。親ウィンドウは1166 × 352 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。太い矢印と青い光は撮影ツールの位置表示。 [調査計画](README.md) · [前回の複数 Variation と Insert](seg-14-wave-tree-variation-drop.md)

## 比較条件

7小節、4/4 の **Segment1.sgp** を各回で複製した。PChannel 1 のレイヤー **a** は第4小節の SfxAlarm が Variation 1、第6小節の SfxAlarm が Variation 2。レイヤー **b** には第2小節の SfxAlarm（Variation 2）がある。PChannel 2 は空。比較した表示マスクは **0、1、2、3**。初期素材の Wave 項目、GUID、開始時刻と長さは共通。 [素材と比較条件](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/fixture.json)

各回で Tree にある **SfxCow.wvp** をダブルクリックして Wave エディターを開き、Ctrl+Tab で Segment1 に戻った。展開した同じ Tree でファイル行または **SfxCow** 子ノードを選び、左ドラッグ。ファイル行の起点は `(97, 286)`、子ノードは `(101, 302)`。解放点は **a の第1小節の空き** `(309, 219)`、**a の第4小節の Alarm の時間内** `(540, 219)`、**b の同じ時刻の空き** `(540, 259)`。座標は親ウィンドウ左上からの px。

![Wave を開くと SfxCow 子ノードが現れ、Transport とエディターに SfxCow が表示される](figures/wave-tree-drop-01-wave-editor.jpg)

![Segment1 に戻り、展開済みの SfxCow.wvp ファイル行を選んだ状態](figures/wave-tree-drop-02-file-source.jpg)

![同じツリーの SfxCow 子ノードを選択。タイムラインは Segment1、Transport は SfxCow](figures/wave-tree-drop-03-child-source.jpg)

## 表示中の Variation とドロップの保存結果

通常コピーで8回、診断用コピーで OLE の追跡を維持して8回比較した。表の追加は SfxCow 1件。両方の方式とも、追加前からある SfxAlarm の3件は元のレイヤー、開始、長さ、所属を維持した。

| Tree の起点・解放先 | 表示 Variation | 通常コピー | OLE の追跡を維持したコピー |
| --- | --- | --- | --- |
| ファイル行 → a の空き | 1 | 追加なし。 [N-File1](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-File1.sgp) | a に追加、所属1。 [L-File1](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/L-File1.sgp) |
| 子ノード → 同じ空き | 1 | 追加なし。 [N-Child1](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-Child1.sgp) | a に追加、所属1。 [L-Child1](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/L-Child1.sgp) |
| ファイル行 → 同じ空き | 1・2 | a に追加、所属1・2。 [N-FileBoth](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-FileBoth.sgp) | a に追加、所属1・2。 [L-FileBoth](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/L-FileBoth.sgp) |
| 子ノード → 同じ空き | 1・2 | 追加なし。 [N-ChildBoth](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-ChildBoth.sgp) | a に追加、所属1・2。 [L-ChildBoth](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/L-ChildBoth.sgp) |
| ファイル行 → 同じ空き | 未選択 | 追加なし。 [N-FileNone](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-FileNone.sgp) | OLE の最終効果は None、追加なし。 [L-FileNone](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/L-FileNone.sgp) |
| ファイル行 → a の第4小節の Alarm 上 | 1。Alarm は表示中 | a に追加、所属1。 [N-Visible](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-Visible.sgp) | a に追加、所属1。 [L-Visible](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/L-Visible.sgp) |
| ファイル行 → a の同じ場所 | 2。Alarm は非表示 | a に追加、所属2。 [N-Hidden](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-Hidden.sgp) | a に追加、所属2。 [L-Hidden](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/L-Hidden.sgp) |
| ファイル行 → b の同じ時刻 | 2。b は空き | 追加なし。 [N-LayerB](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-LayerB.sgp) | b に追加、所属2。 [L-LayerB](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/L-LayerB.sgp) |

成功後は SfxCow のラベルと波形が赤く選択され、Tree は Segment1 の子ノード、Transport は Segment1 を表示した。第1小節の追加は物理開始 **1344 clocks（1:2:4:0）**、論理開始 **768 clocks**、長さ **2225 clocks**。第4小節の追加は物理開始 **10560 clocks（4:2:4:0）**、論理開始 **9984 clocks**、長さ **2225 clocks**。表示中の既存 Alarm と同じレイヤーに追加した回では、波形の物理範囲が **1288 clocks** 重なった。非表示の条件でも保存上の重なりは同じ。b の回のレイヤー番号は1。全追加で SfxCow の GUID を保持した。 [保存値一覧](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/measurements.json)

![通常コピーのファイル行。Variation 1・2 が選ばれ、新しい SfxCow の波形が赤い](figures/wave-tree-drop-04-native-both.jpg)

![通常コピーで表示中の青い Alarm に赤い Cow を追加。同じレイヤーに重なる](figures/wave-tree-drop-05-native-visible.jpg)

![同じ位置で Variation 2 のみ表示。追加した Cow が見え、第4小節の Alarm は非表示](figures/wave-tree-drop-06-native-hidden.jpg)

![Variation 未選択の通常コピー。波形は表示されず、ファイル行に選択が残る](figures/wave-tree-drop-07-native-no-selection.jpg)

![追跡を維持してレイヤー b に追加。第4小節の赤い Cow は下段に表示される](figures/wave-tree-drop-08-alternate-layer.jpg)

## 押下中のコピー・禁止カーソル

通常コピーでは Win32 のカーソルと左ボタンを並行して採取した。**Variation 1・2 のファイル行**ではWindows が左ボタン押下を報告した16サンプル中5件にコピー形状、**非表示の Alarm と同じ場所**では7サンプル中6件にコピー形状が出た。コピー形状は矢印の右下に小さな四角とプラス記号がある。採取時の分類名は `Other`。**Variation 未選択**では押下中の12サンプル中3件が標準の禁止カーソル `No` だった。子ノード2条件の押下サンプル（20件と18件）は Arrow。複数選択からの追加と非表示の重なりの試行では、解放後に Wait も各1件採取した。 [コピー形状の採取値](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/tools/Cursor-N-FileBoth/samples.csv) · [禁止カーソルの採取値](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/tools/Cursor-N-FileNone/samples.csv) · [全条件の集計](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/measurements.json)

![通常コピーで押下中にも採取された矢印とプラス記号付きのカーソル](figures/wave-tree-drop-09-native-copy-cursor.png)

![Variation 未選択の押下中に採取された標準の禁止カーソル](figures/wave-tree-drop-10-native-no-cursor.png)

## OLE の候補と確定

診断用コピーの **O-File1** では、Variation 1 のファイル行で `DragEnter` の効果は **Copy**。初回の `QueryContinueDrag` ですでに左ボタンの入力値が0で、`DragOver` は0回。`Drop` の最終効果は **None** で、保存上の追加もなかった。 [O-File1](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/O-File1.sgp)

診断用コピーの **L** の8条件では、同じアプリの `DoDragDrop` が始まってから、`IDropSource` と対象の `IDropTarget` に渡る左ボタンのビットを、撮影まで短時間だけ保持した。画面操作でドラッグした座標とデータはそのまま使った。撮影後は元の入力値0を渡し、`DoDragDrop` の終了と保存を確認した。各回の `DragOver` は20〜24回。Variation を選んでいた7条件はいずれも Copy が候補となって追加が確定し、未選択のケースは None のまま `DragLeave` が呼ばれた。ファイル行と子ノードの両方が `DoDragDrop` に達し、同じ条件では追加された参照、開始時刻、レイヤーと所属が一致した。 [OLE の全記録](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/app/drag-events.csv) · [診断コード](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/tools/wave_tree_probe.cpp)

下の追跡中の図は上記の診断条件で撮った。通常コピーのカーソルは別に実際のボタン状態と併せて採取した。この回では、通常入力で十分に長く保持した子ノードの確定は未測定。後の追試では短い押下のまま、無改変コピーの子ノードでもコピー形状と追加が1件成立した。 [子ノードからの通常ドロップの追試](seg-14-wave-child-native-drop.md)

![診断用の通過観測。Copy が候補になったが追跡が続かず、追加なし](figures/wave-tree-drop-11-short-ole-file.jpg)

![ファイル行で OLE 追跡が有効な間。ポインターの右下にコピーの印が見える](figures/wave-tree-drop-12-tracking-file.jpg)

![ファイル行の解放後。Variation 1 に属する赤い SfxCow が追加された](figures/wave-tree-drop-13-file-after.jpg)

![子ノードで OLE 追跡が有効な間。Transport は SfxCow、ポインター右下にコピーの印](figures/wave-tree-drop-14-tracking-child.jpg)

![子ノードの解放後。Variation 1・2 に属する赤い Cow が追加された](figures/wave-tree-drop-15-child-after.jpg)

![Variation 未選択で OLE を追跡中。ターゲットの効果は None](figures/wave-tree-drop-16-tracking-no-selection.jpg)

## 通常コピーの保存を開き直す

Variation 1・2 のファイル行ドロップが確定した SGP を別の作業用 Project に複製し、開き直した。追加波形を選び F11 で **Wave Properties** を表示すると、参照先は **FarmGameProject: SfxCow**、Start は **1:2:4:0**、End は **2:1:4:−79**。**Variations** タブの1と2にチェックが入っていた。

Properties を閉じ、上段の1または2ボタンをダブルクリックして単独表示し、それぞれ保存した。SfxCow は両方の表示で残り、元の Alarm は1と2に応じて入れ替わった。表示マスクは**1 と 2**、追加した Wave 項目の所属マスクはどちらも **3**。 [R-One](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/R-One.sgp) · [R-Two](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/R-Two.sgp)

![通常コピーの保存を開き直すと、Cow と両 Variation の Alarm が表示される](figures/wave-tree-drop-17-reopened.jpg)

![再読込した Cow の Wave Properties。参照、Start と End](figures/wave-tree-drop-18-wave-properties.jpg)

![追加した Cow の Variations。1と2にチェックが入っている](figures/wave-tree-drop-19-wave-variations.jpg)

![Variation 1 を単独表示。Cow と第4小節の Alarm](figures/wave-tree-drop-20-display-one.jpg)

![Variation 2 を単独表示。Cow と第2・6小節の Alarm](figures/wave-tree-drop-21-display-two.jpg)

## 記録と復帰

通常操作8件、診断操作9件、表示切替の再保存2件を照合した。診断用コピーで読み込んだ Wave Strip Manager と Timeline はインストール済み版と同じファイルハッシュ。撮影時刻が OLE のターゲット進入後で各回の解放指示より前であることも、8件すべてで照合した。 [コンポーネントのハッシュ](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/tools/component-hashes.json) · [読み込み先](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/tools/loaded-modules.json) · [照合コード](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/audit_wave_tree_routing.py)

終了時は元の原版コピー1件で Project を閉じ、x50% と View の4項目を確認した。 [復帰時のプロセス](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/captures/99-original-processes.json)

![調査前と同じ View の4項目](figures/wave-tree-drop-22-view.jpg)

