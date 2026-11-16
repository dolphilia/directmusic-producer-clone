# SEG-14　Segment Trigger と Script Track の OLE コピー・移動の確定

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900、Windows 11 25H2、96 DPI。親ウィンドウは1166 × 352 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。青い光と太い矢印は撮影ツールの位置表示。 [調査計画](README.md) · [Segment Trigger の OLE 調査](seg-14-trigger-ole-routing.md) · [Script Track の Ctrl・Shift 調査](seg-14-script-modifier-gestures.md)

前回の短いドラッグでは、Copy が候補になっても `DragOver` に達しない回があった。今回は [Wave Track で使った採取方法](seg-14-wave-tree-drop-routing.md) を用い、診断用コピーで **Move 8件、Copy 8件**の確定を保存で確認した。各トラックで同じ凍結素材を複製し、1 Tick 差を調べる4回だけ解放先の Start Time を変更した。座標は親ウィンドウ左上が原点。 [試行ごとの入力](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/fixture.json)

## Segment Trigger

**BGDawn** は4小節、4/4、100 BPM。元の SSBird は **2:2:300**、accordion (Heartland) は **3:2:300**。単位は Bar:Beat:Tick。単独では SSBird `(476, 198)`、複数では SSBird を選んでから accordion `(620, 198)` を起点にした。

### 空の拍に解放する

| 操作 | 解放先 | 保存された結果 |
| --- | --- | --- |
| SSBird を Move | 第4小節第3拍 `(808, 198)` | SSBird **4:3:300**、accordion **3:2:300**。 [L-T-OneMove](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-T-OneMove.sgp) |
| 同じ SSBird を Copy | 同じ座標 | 元の SSBird **2:2:300** と accordion **3:2:300** に加え、SSBird **4:3:300**。 [L-T-OneCopy](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-T-OneCopy.sgp) |
| 2件を Shift の範囲から Move | 同じ座標 | SSBird **3:3:300**、accordion **4:3:300**。元の位置からは両方とも消える。 [L-T-GroupMove](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-T-GroupMove.sgp) |
| 同じ範囲を Copy | 同じ座標 | 元の2件を残し、SSBird **3:3:300** と accordion **4:3:300** を追加。 [L-T-GroupCopy](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-T-GroupCopy.sgp) |

単独操作で SSBird の所属は3840から10752 clocks、Start Time は4140から11052 clocks。複数操作では両項目が **3840 clocks（5拍）**ずれ、2件の間隔と Tick 300 を保持した。どちらも解放前のラベルは元の座標に表示され、確定すると送り先が濃紺になった。Copy のカーソルには右下にプラス記号が見える。

![単独 Move の追跡中。元の SSBird が選択され、解放予定位置に点線枠付きの矢印](figures/ole-tracked-01-trigger-move-active.jpg)

![Move 確定後。SSBird は第4小節第3拍に移動した](figures/ole-tracked-02-trigger-move-after.jpg)

![同じ座標で単独 Copy を追跡中。ポインター右下にプラス記号](figures/ole-tracked-03-trigger-copy-active.jpg)

![Copy 確定後。元と送り先に SSBird がある](figures/ole-tracked-04-trigger-copy-after.jpg)

![2件の Move 後。両方の移動先が濃紺](figures/ole-tracked-05-trigger-group-move.jpg)

![2件の Copy 後。元の2件と、選択された送り先の2件](figures/ole-tracked-06-trigger-group-copy.jpg)

### 既存の accordion と同じ拍に解放する

SSBird から `(620, 198)` へドラッグした。元の accordion の Start Time だけを **3:2:300** または **3:2:301** に設定した。Belongs To は両条件とも3:2。

| accordion の Tick | Move 後 | Copy 後 |
| --- | --- | --- |
| **300** | 第3小節第2拍に SSBird 1件。第2小節の SSBird が移り、第3小節の accordion が置き換わった。 [L-T-IntoMove](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-T-IntoMove.sgp) | 第2小節第2拍の SSBird を残し、第3小節第2拍は SSBird 1件に置き換わった。 [L-T-IntoCopy](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-T-IntoCopy.sgp) |
| **301** | 第3小節第2拍に SSBird **300** と accordion **301** の両方が残った。 [L-T-DiffMove](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-T-DiffMove.sgp) | 元の SSBird に加え、解放先に SSBird **300** と accordion **301** の2件。 [L-T-DiffCopy](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-T-DiffCopy.sgp) |

同じ開始時刻だった解放先のラベルは直立。1 Tick 差の2件が残った解放先は斜体。Copy の保存を Project から開き直して同じ拍を選ぶと、F11 の **Segment/Motif Trigger Properties** は最初に Segment の SSBird **3:2:300** を表示した。右クリックの **Cycle Items** で Motif の accordion **3:2:301** に切り替わった。 [再表示した SSBird](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/captures/T-reopen-bird-properties-a11y.json) · [再表示した accordion](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/captures/T-reopen-motif-properties-a11y.json)

![同じ Tick に Move。既存の accordion は SSBird に置き換わった](figures/ole-tracked-07-trigger-same-move.jpg)

![同じ Tick に Copy。元の SSBird が残り、解放先は直立の SSBird](figures/ole-tracked-08-trigger-same-copy.jpg)

![1 Tick 差の拍に Move。解放先の SSBird は斜体](figures/ole-tracked-09-trigger-diff-move.jpg)

![1 Tick 差の拍に Copy。元は直立、解放先は斜体](figures/ole-tracked-10-trigger-diff-copy.jpg)

![再読込して選んだ Segment。SSBird の Tick は300](figures/ole-tracked-11-trigger-bird-properties.jpg)

![Cycle Items 後の Motif。accordion の Tick は301](figures/ole-tracked-12-trigger-motif-properties.jpg)

## Script Track

**BGPredawn** は38小節、1/4、100 BPM。第3小節には ManualTrace **3:1:0** と TrackTrace **3:1:1**、第5小節には ManualTrace **5:1:0**、第6小節には Quick response の TrackTrace **6:1:0／Belongs To 7:1**、第9小節には ManualTrace **9:1:0**。全項目が Script5 を参照する。ドラッグの起点は Quick response の文字 `(588, 198)`。複数の試行は第3小節 `(408, 198)` を選んでから始めた。

### 空の拍に解放する

| 操作 | 解放先 | 保存された結果 |
| --- | --- | --- |
| TrackTrace を Move | 第7小節 `(654, 198)` | Start Time **7:1:0**、Belongs To **8:1** に移動。 [L-S-OneMove](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-S-OneMove.sgp) |
| 同じ TrackTrace を Copy | 同じ座標 | 元の **6:1:0／7:1** と、新しい **7:1:0／8:1** の2件。 [L-S-OneCopy](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-S-OneCopy.sgp) |
| 第3〜6小節の範囲を Move | 第11小節 `(879, 198)` | 4件を第8・10・11小節へ移動。第9小節の ManualTrace は元の位置。 [L-S-GroupMove](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-S-GroupMove.sgp) |
| 同じ範囲を Copy | 同じ座標 | 元の5件と、同じ送り先の4件の計9件。 [L-S-GroupCopy](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-S-GroupCopy.sgp) |

複数操作では、同じ拍にあった2件を両方とも第8小節へ入れ、Start Time は **5376・5377 clocks**、Belongs To は両方とも **5376 clocks**。第10小節の ManualTrace は6912 clocks。第11小節の TrackTrace は **Start Time 11:1:0**（7680 clocks）、**Belongs To 12:1**（8448 clocks）。移動量は **3840 clocks（5小節）**で、元の Timing と Script 参照も保持した。

![単独 Copy の追跡中。第6小節の TrackTrace を選択し、第7小節にコピーカーソル](figures/ole-tracked-13-script-copy-active.jpg)

![単独 Move 後。第7小節に TrackTrace が表示される](figures/ole-tracked-14-script-move-after.jpg)

![単独 Copy 後。第6・7小節に TrackTrace が表示される](figures/ole-tracked-15-script-copy-after.jpg)

![複数 Move 後。第9小節の ManualTrace を残し、第8・10・11小節に選択が移る](figures/ole-tracked-16-script-group-move.jpg)

![複数 Copy 後。元のラベルが残り、第8・10・11小節に選択された項目が増える](figures/ole-tracked-17-script-group-copy.jpg)

### 既存の ManualTrace と同じ拍に解放する

第6小節の TrackTrace を第5小節 `(520, 198)` へドラッグすると、到着した TrackTrace は **Start Time 5:1:0、Belongs To 6:1、Quick response**。既存の ManualTrace は Belongs To が5:1で、Start Time を **5:1:0** または **5:1:1** に設定した。

| 既存 ManualTrace の Tick | Move 後 | Copy 後 |
| --- | --- | --- |
| **0** | 第5小節は TrackTrace 1件。ManualTrace は置き換わり、元の第6小節の TrackTrace は消えた。 [L-S-IntoMove](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-S-IntoMove.sgp) | 第6小節に元の TrackTrace が残り、第5小節は TrackTrace 1件。 [L-S-IntoCopy](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-S-IntoCopy.sgp) |
| **1** | 第5小節には TrackTrace **0** と ManualTrace **1**。元の第6小節の TrackTrace は消えた。 [L-S-DiffMove](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-S-DiffMove.sgp) | 第5小節の2件と、元の第6小節の TrackTrace が残った。 [L-S-DiffCopy](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/saved/L-S-DiffCopy.sgp) |

同じ Start Time では、Belongs To が異なる ManualTrace が置き換わった。1 Tick 差では保存に TrackTrace **3072／3840 clocks** と ManualTrace **3073／3072 clocks** が共存した。数値は Start Time／Belongs To の順。Copy の保存を開き直し、最初に表示された斜体の **TrackTrace** と、**Cycle Routines** 後に表示された **ManualTrace** を F11 で確認した。 [再表示した TrackTrace](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/captures/S-reopen-first-properties-a11y.json) · [再表示した ManualTrace](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/captures/S-reopen-second-properties-a11y.json)

![同じ Tick に Move。第5小節の ManualTrace が TrackTrace に置き換わる](figures/ole-tracked-18-script-same-move.jpg)

![同じ Tick に Copy。第5小節の置換と第6小節の元の項目](figures/ole-tracked-19-script-same-copy.jpg)

![1 Tick 差の拍に Move。第5小節の TrackTrace は斜体](figures/ole-tracked-20-script-diff-move.jpg)

![1 Tick 差の拍に Copy。第5小節の斜体と第6小節の元の項目](figures/ole-tracked-21-script-diff-copy.jpg)

![開き直した第5小節。TrackTrace の Start Time は5:1:0](figures/ole-tracked-22-tracktrace-properties.jpg)

![Cycle Routines 後。ManualTrace の Start Time は5:1:1](figures/ole-tracked-23-manualtrace-properties.jpg)

## 診断用コピーと照合範囲

診断用コピーでは元の `DoDragDrop` が始まってから、`IDropSource` と `IDropTarget` の左ボタンのビットを撮影まで短時間保持した。単独試行の Copy は OLE 側に `MK_CONTROL` を指定した。複数試行ではマウスメッセージ側に Shift を指定し、OLE 側にも Shift を渡して、Copy のときは Ctrl を加えた。全回で元の OLE データと座標を渡し、撮影後に左ボタンの入力値0を渡した。

16件で `DragOver` を各13〜23回観測した。実際にターゲットへ入った後から解放の指示を出す前に撮影し、`DragEnter`、`DragOver`、`Drop`、`DoDragDrop` の各効果を保存値と照合した。読み込んだ5つの元コンポーネントはインストール済み版と同じハッシュ。今回のキー状態 API では Ctrl と Shift は非押下。通常入力でキーを保持した確定条件は未測定。 [OLE の入力値と効果](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/app/drag-events.csv) · [保存値と照合結果](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/measurements.json) · [診断コード](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/tools/tracked_ole_probe.cpp) · [コンポーネントのハッシュ](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/tools/component-hashes.json) · [照合コード](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/audit_tracked_ole.py)

検証後は元の原版コピー1件で Project を閉じ、x50% と View の4項目を確認した。 [復帰時のプロセス](../../../work/original-gui/SEG-14-ole-tracked-copy-move/20261115T233423914Z/captures/99-original-processes.json)

![元の原版コピーに復帰した View。調査用の4項目にチェック](figures/ole-tracked-24-view.jpg)

