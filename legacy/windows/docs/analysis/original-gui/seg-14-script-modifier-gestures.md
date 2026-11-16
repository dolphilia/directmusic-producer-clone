# SEG-14　Script Track の Ctrl・Shift 選択とドラッグ中のカーソル

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900、Windows 11 25H2、96 DPI。親ウィンドウは1166 × 352 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。図中の太い矢印と青い光は撮影ツールの位置表示。 [調査計画](README.md) · [前回の同一拍の選択と通常ドラッグ](seg-14-script-selection-drag.md)

## 入力

各回で同じ凍結 **Modifiers** Project を複製した。BGPredawn と空の貼り付け先 BGDawn は38小節、1/4、100 BPM。以下の5件は共通の Script5 を参照する。座標は親ウィンドウ左上からの px。BGPredawn の第3、4、6、7、9小節内の Script 行は、それぞれ x=408、480、588、654、760、y=198。貼り付け先 BGDawn の第12小節は `(701, 198)`。 [入力の保存値とハッシュ](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/fixture.json)

| Routine | Start Time | Belongs To | Timing |
| --- | --- | --- | --- |
| ManualTrace | 3:1:0 | 3:1 | Before Time Stamp |
| TrackTrace | 3:1:1 | 3:1 | At Time Stamp |
| ManualTrace | 5:1:0 | 5:1 | Before Time Stamp |
| TrackTrace | 6:1:0 | 7:1 | Quick response |
| ManualTrace | 9:1:0 | 9:1 | Before Time Stamp |

## 通常版での押下中と解放後

第6小節を単独選択して第7小節へドラッグした回と、第7小節のルーラーを選んでから Script 行の第6小節で Ctrl+A を使い、同じ座標でドラッグした回を比較した。前者は第6小節だけが濃紺、後者は空セルも含めて行が濃紺のまま。両方とも保存した5件の時刻は入力と一致した。前回は全選択の1回で全件が1小節動いており、通常ドラッグの移動成立条件は追試が必要。 [N-Single](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/N-Single-BGPredawn.sgp) · [N-All](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/N-All-BGPredawn.sgp)

ルーラーの `(395, 135) → (620, 135)` では、第3〜6小節のルーラーが濃紺、Script 行は灰色。縦の位置線は第3小節先頭で、Offset は **1.200秒**。この操作の保存値も入力と一致した。 [N-Ruler](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/N-Ruler-BGPredawn.sgp)

![通常版。第6小節の TrackTrace を選んだドラッグ前](figures/script-mod-01-single-before.jpg)

![第7小節へ解放した後。元の第6小節が選択されている](figures/script-mod-02-single-after.jpg)

![Ctrl+A から同じ位置にドラッグした後。空の拍も選択に含まれる](figures/script-mod-03-all-after.jpg)

![第3〜6小節のルーラー範囲と、灰色の Script 行](figures/script-mod-04-ruler-after.jpg)

通常版3条件と診断用コピー3条件で Win32 のカーソルと左ボタンを採取した。6条件の押下サンプルは各18〜19件、押下かつ Producer が捕捉していたものは各1〜10件。どちらもすべて **Arrow**。通常版で Script 行をドラッグした2回と診断用コピーの修飾なし・Shift の回は、解放直後に矢印の右下に点線枠がある別のカーソルを1サンプルずつ記録した。ルーラーの回と、OLE 側にも Ctrl を渡した回のサンプルは Arrow。 [通常の Script 行のサンプル](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/tools/Cursor-N-Single/samples.csv) · [ルーラーのサンプル](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/tools/Cursor-N-Ruler/samples.csv) · [各条件の集計](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/measurements.json)

![通常版の Script 行で解放直後に採取したネイティブカーソル](figures/script-mod-05-native-cursor.png)

## 修飾クリックと、貼り付けで確認した選択の中身

診断用コピーで第3小節を通常クリックしてから、指定した左クリックのマウスメッセージに Ctrl・Shift のビットを渡した。選択を撮影して F11 を確認した後、5条件で Ctrl+C。空の BGDawn の第12小節へ Ctrl+V し、実際にコピーされた項目を保存から数えた。

| 2回目の入力 | BGPredawn の表示 | BGDawn への貼り付け |
| --- | --- | --- |
| 第9小節を通常クリック | 第9小節だけが濃紺 | 第12小節に ManualTrace 1件。 [K-Plain](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/K-Plain-BGDawn.sgp) |
| 第9小節を Ctrl | 第3・9小節が離れたまま選択 | 第12・18小節に ManualTrace 各1件。 [K-Ctrl](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/K-Ctrl-BGDawn.sgp) |
| 第3小節で Cycle Routines、その後第9小節を Ctrl | 第3小節側は斜体の TrackTrace、第9小節側は ManualTrace | 第12小節に TrackTrace **12:1:1**、第18小節に ManualTrace。 [K-Cycled](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/K-Cycled-BGDawn.sgp) |
| 第9小節を Shift | 空の第4・7・8小節を含めて第3〜9小節が連続選択 | 第12小節の2件と第14・15・18小節の各1件。 [K-Shift](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/K-Shift-BGDawn.sgp) |
| 第9小節を Ctrl＋Shift | 第3〜9小節が連続選択 | Shift の貼り付けと同じ5件、同じ SHA-256。 [K-Both](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/K-Both-BGDawn.sgp) |
| 選択済みの第3小節を Ctrl | 濃紺が消え、Properties の Routine 欄も空になる | 選択の画面と元 Segment を保存。 [K-Toggle](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/K-Toggle-BGPredawn.sgp) |
| 空の第4小節を Ctrl | 第3小節と空の第4小節が濃紺。Properties には ManualTrace が残る | 選択の画面と元 Segment を保存。 [K-Empty](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/K-Empty-BGPredawn.sgp) |

Ctrl で離れた小節を追加した場合、第3小節からコピーされたのは、その時点で表示されていた1件。Shift で範囲にした場合、第3小節の ManualTrace と TrackTrace の両方が第12小節へ入った。両者の Start Time は **8448・8449 clocks**、Belongs To はともに **8448 clocks**。長い範囲にある Quick response の TrackTrace は **Start Time 15:1:0**（10752 clocks）、**Belongs To 16:1**（11520 clocks）で、元の1小節差を保持した。 [貼り付けごとの保存値](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/measurements.json)

![通常クリックで第9小節だけを選択](figures/script-mod-06-click-plain.jpg)

![Ctrl ビットによる第3・9小節の離れた選択](figures/script-mod-07-click-ctrl.jpg)

![離れた2件を選択した場合の Multiple Routines Selected](figures/script-mod-08-multiple-properties.jpg)

![Shift ビットで第3〜9小節を連続選択](figures/script-mod-09-click-shift.jpg)

![Ctrl＋Shift ビットでの同じ連続範囲](figures/script-mod-10-click-ctrl-shift.jpg)

![Shift で選んだ5件を別 Segment の第12小節から貼り付けた状態](figures/script-mod-11-kept-overlap.jpg)

![選択済みの第3小節に Ctrl ビットを渡して選択解除](figures/script-mod-12-click-toggle.jpg)

![Ctrl ビットで空の第4小節も選択。第3小節の項目は残る](figures/script-mod-13-click-empty.jpg)

![Cycle Routines で第3小節に TrackTrace を表示](figures/script-mod-14-cycle-visible.jpg)

![切り替え後に離れた選択を貼り付け、第12小節に TrackTrace が入った](figures/script-mod-15-cycle-paste.jpg)

## 第6小節の Routine からドラッグしたときの OLE

第3小節を通常選択してから、第6小節の TrackTrace `(588, 198)` を第7小節の空の位置 `(654, 198)` へ左ドラッグした。6回で `DoDragDrop` に Copy と Move が許可された。`DragEnter` の候補、解放後の選択、保存値を照合した。

| マウスメッセージ | OLE 側の Ctrl・Shift | 解放後の選択 | `DragEnter` の候補と保存 |
| --- | --- | --- | --- |
| 通常 | 入力値のまま | 第6小節の TrackTrace | Move。 [D-Plain](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/D-Plain-BGPredawn.sgp) |
| Ctrl | Ctrl | 第3・6小節 | Copy。 [D-Ctrl](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/D-Ctrl-BGPredawn.sgp) |
| Ctrl | 入力値のまま | 第3・6小節 | Move。 [D-CtrlMsg](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/D-CtrlMsg-BGPredawn.sgp) |
| Shift | Shift | 第3〜6小節 | Move。 [D-Shift](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/D-Shift-BGPredawn.sgp) · [D-Shift2](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/D-Shift2-BGPredawn.sgp) |
| Ctrl＋Shift | Ctrl＋Shift | 第3〜6小節 | Copy。 [D-Both](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/D-Both-BGPredawn.sgp) |

6回とも初回の `QueryContinueDrag` で入力の左ボタンのビットが0。`DragOver` は記録されず、`Drop` と `DoDragDrop` の最終効果はすべて None。保存した5件の Start Time と Belongs To、Timing、参照は入力と一致した。OLE 側の Ctrl で Copy の候補を観測した。追試では OLE の追跡を維持して単独・複数の Copy と Move を確定し、保存時刻も比較した。通常入力での確定条件は追試に残る。 [追跡中のコピー・移動確定](seg-14-ole-tracked-copy-move.md) [OLE とマウスメッセージの記録](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/app/drag-events.csv)

![診断用コピーの通常ドラッグ。第6小節だけが選択されている](figures/script-mod-16-drag-plain.jpg)

![Ctrl ビット付きドラッグ。第3・6小節の離れた選択](figures/script-mod-17-drag-ctrl.jpg)

![Shift ビット付きドラッグ。第3〜6小節の範囲](figures/script-mod-18-drag-shift.jpg)

![Ctrl＋Shift ビット付きドラッグ。連続範囲が選択され、OLE では Copy が候補](figures/script-mod-19-drag-both.jpg)

## 空の拍からの Shift ドラッグと解放前後

第3小節を選び、空の第4小節 `(480, 198)` から第7小節 `(654, 198)` へ Shift のビットを指定してドラッグした。この回は `DoDragDrop` が現れず、Script のマウス捕捉が続く状態で `WM_LBUTTONUP` を取得できた。配送前の画像では第3小節が濃紺。配送後は開始側の第4小節も濃紺となり、第7小節のポインター付近には選択が増えなかった。F11 は **Multiple Routines Selected**。保存した5件の時刻は元の通り。 [D-Blank](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/saved/D-Blank-BGPredawn.sgp)

![空の第4小節から Shift でドラッグ。解放メッセージの配送を待たせた画面](figures/script-mod-20-blank-release-pending.jpg)

![解放処理後。第3・4小節が選択され、第7小節は淡い黄色](figures/script-mod-21-blank-after.jpg)

解放前の図は診断用コピーで元の `WM_LBUTTONUP` の配送だけを約3.5秒待たせて採取した。撮影時刻は待機開始の約3.14秒後、配送再開の約0.36秒前。押下中のカーソルは別の試行で Win32 のボタン状態と併せて採取した。 [撮影時刻](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/captures/D-Blank-release-pending.json) · [照合結果](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/measurements.json)

## 診断用コピーと終了時の状態

診断では Script Designer、Script Strip Manager、Timeline の元のコンポーネントをコピーして使用した。指定座標のマウスメッセージと OLE コールバックで Ctrl・Shift のビットを個別に指定した。キー状態 API のログでは Ctrl・Shift とも非押下。全17回の元 Segment の保存は同一ハッシュで、Script の5件、Tempo、TimeSig のレコードを照合した。Script のグループマスクは各保存で全32グループ。貼り付けの5保存も別途比較した。 [診断コード](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/tools/script_probe.cpp) · [モジュールとハッシュ](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/tools/loaded-modules.json) · [コンポーネントの照合](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/tools/component-hashes.json) · [保存・操作の監査コード](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/audit_script_gestures.py)

作業後は元の原版コピー1件で Project を閉じ、x50% と View の4項目を確認した。 [復帰時のプロセス](../../../work/original-gui/SEG-14-script-modifier-gestures/20261115T224945616Z/captures/99-original-processes.json)

![復帰後の View。調査用の4項目だけが有効](figures/script-mod-22-view.jpg)

