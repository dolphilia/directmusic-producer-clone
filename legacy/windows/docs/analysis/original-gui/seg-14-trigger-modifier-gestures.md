# SEG-14　Segment Trigger の Ctrl・Shift ドラッグ

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900、Windows 11 25H2、96 DPI。通常の作業用コピーで4条件、Ctrl・Shift のマウスメッセージを計測した診断用コピーで12条件を試した。画像の主ウィンドウは1166 × 352 px。太い矢印と青い光は撮影ツールの位置表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。 [調査計画](README.md) · [前回の通常ドラッグ](seg-14-trigger-drag.md)

## 素材と押下位置

毎回同じ凍結 Project を複製した。**BGDawn** は4小節、4/4、100 BPM。Segment Trigger は Group 1。**SSBird** は Segment、**accordion (Heartland)** は Motif。どちらも Secondary、Immediate、Quick Response。保存値は SSBird が所属拍 **2:2**（3840 clocks）、Start Time **2:2:300**（4140 clocks）。accordion は **3:2**（6912 clocks）と **3:2:300**（7212 clocks）。1拍は768 clocks。 [入力ハッシュ](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/fixture.json)

| 条件 | 操作前 | 左ドラッグ（親ウィンドウ左上からの px） |
| --- | --- | --- |
| A | 開いた直後 | SSBird の文字 `(476, 198)` から空の第4小節第3拍 `(808, 198)` |
| B | SSBird をクリック済み | accordion の所属拍の文字 `(620, 198)` から同じ空の拍 |
| C | SSBird をクリック済み | accordion が次の拍にはみ出した文字 `(684, 198)` から同じ空の拍 |
| D | SSBird をクリック済み | accordion の所属拍の文字 `(620, 198)` から下の Oboe の Sequence `(808, 258)` |

![起動直後の BGDawn。SSBird と accordion がそれぞれ所属拍の先頭から描かれる](figures/trigger-mod-01-initial.jpg)

## 通常のコピーでの移動とカーソル

A は、SSBird が選ばれて第4小節第3拍へ移った。保存された所属拍は10752 clocks、Start Time は11052 clocks（**4:3:300**）。元の位置からは消え、凍結入力と同じ参照・境界フラグ・拍内の Tick 300 を保持した。前回の調査では同じ所属拍からのドラッグで元の位置に選択が出た。今回も診断用コピーの修飾なしの A では元の位置が選択された。通常の操作で移動が成立する条件には追試が必要。 [N-A](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/N-A.sgp) · [K-A-0](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-A-0.sgp)

B、C、D の両 Trigger の所属拍と Start Time は入力と一致。B は accordion のラベルが反転し、C ははみ出している文字と選択した拍の重なり部分だけが反転した。D は下の Sequence が淡い黄色になった。 [N-B](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/N-B.sgp) · [N-C](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/N-C.sgp) · [N-D](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/N-D.sgp)

![通常ドラッグ直後。SSBird は第4小節第3拍で選択されている](figures/trigger-mod-02-native-move.jpg)

通常4条件では左ボタンの押下を各12〜17サンプル確認した。押下中かつ Producer がマウスを捕捉していたサンプルは各1〜11件。すべて標準の **Arrow**。通常の A・B と、診断用コピーの B の4条件では、ボタンが解放された直後に別カーソルも1〜2サンプル採取した。図は A で Win32 が返した32 × 32 px のカーソル。矢印の右下に小さな点線枠がある。 [通常の A の取得値](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/tools/Cursor-N-A/samples.csv) · [Shift ビットを渡した B の取得値](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/tools/Cursor-K-B-4/samples.csv) · [照合結果](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/measurements.json)

![解放直後に採取された Win32 のカーソル。矢印の右下に点線枠](figures/trigger-mod-03-native-cursor.png)

## Segment Trigger 内に解放する

診断用コピーの **K** の条件では、指定した起点の `WM_LBUTTONDOWN` と追跡中のマウスメッセージに、下表の修飾ビットを指定した。表の「Ctrl」「Shift」はこの入力条件を指す。

| 条件とビット | 解放後の選択 | 保存上の位置 |
| --- | --- | --- |
| A・修飾なし | 元の SSBird の拍 | 2件とも入力と一致。 [K-A-0](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-A-0.sgp) |
| A・Ctrl | 移動先の第4小節第3拍 | SSBird が **4:3:300**。 [K-A-8](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-A-8.sgp) |
| A・Shift | 第1小節先頭から SSBird の拍までの連続範囲 | 2件とも入力と一致。 [K-A-4](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-A-4.sgp) |
| A・Ctrl＋Shift | 元の SSBird の拍 | 2件とも入力と一致。 [K-A-12](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-A-12.sgp) |
| B・修飾なし | accordion の拍 | 2件とも入力と一致。 [K-B-0](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-B-0.sgp) |
| B・Ctrl | 先に選んでいた SSBird の拍 | 2件とも入力と一致。 [K-B-8](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-B-8.sgp) |
| B・Shift | 移った先の SSBird と accordion の拍 | SSBird **3:3:300**、accordion **4:3:300**。 [K-B-4](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-B-4.sgp) |
| B・Ctrl＋Shift | SSBird の拍から accordion の所属拍までの連続範囲 | 2件とも入力と一致。 [K-B-12](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-B-12.sgp) |
| C・Ctrl | SSBird の拍と、押下した第3小節第3拍 | 2件とも入力と一致。 [K-C-8](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-C-8.sgp) |
| C・Shift | SSBird の拍から、押下した第3小節第3拍までの連続範囲 | 2件とも入力と一致。 [K-C-4](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-C-4.sgp) |

B・Shift の回は両方の所属拍が5拍後へ動いた。SSBird は所属拍7680 clocks、Start Time 7980 clocks。accordion は所属拍10752 clocks、Start Time 11052 clocks。2件の間隔と拍内の Tick 300 を保持した。A・Ctrl の回は SSBird が1件のまま移った。Windows の OLE ドラッグ内でキーを保持した場合のコピー成立条件には追試が必要。

![条件Bの開始前。SSBird の所属拍だけが濃紺で選択されている](figures/trigger-mod-04-bird-anchor.jpg)

![条件Bで修飾なし。accordion の所属拍が選択される](figures/trigger-mod-05-motif-plain.jpg)

![条件Bで Ctrl ビット。SSBird の所属拍が選択されたまま](figures/trigger-mod-06-motif-ctrl.jpg)

![条件Bで Shift ビット。移動先の両ラベルが選択されている](figures/trigger-mod-07-motif-shift.jpg)

![条件Bで Ctrl＋Shift ビット。両ラベルを含む連続範囲が選択されている](figures/trigger-mod-08-motif-both.jpg)

![条件Aで修飾なし。元の SSBird の拍が選択された](figures/trigger-mod-09-bird-plain.jpg)

![条件Aで Ctrl ビット。SSBird が第4小節第3拍へ移動した](figures/trigger-mod-10-bird-ctrl.jpg)

![条件Aで Shift ビット。第1小節先頭から SSBird までが連続選択された](figures/trigger-mod-11-bird-shift.jpg)

![条件Aで Ctrl＋Shift ビット。SSBird の拍が選択された](figures/trigger-mod-12-bird-both.jpg)

![通常版でラベルのはみ出した文字からドラッグ。押下した拍に反転部分が現れる](figures/trigger-mod-13-tail-plain.jpg)

![はみ出した文字の位置で Ctrl ビット。離れた2拍が選ばれる](figures/trigger-mod-14-tail-ctrl.jpg)

![はみ出した文字の位置で Shift ビット。押下した拍までが連続選択される](figures/trigger-mod-15-tail-shift.jpg)

## 下の Sequence に解放する

3条件とも Sequence の背景が淡い黄色になり、Segment Trigger の2件は同じ時刻に保存された。通常と Shift の回は Sequence の保存トラックが入力と一致。Ctrl の回は Oboe の Sequence に **MIDI 72、Velocity 100、PChannel 0** のノートが1件加わった。開始は **6912 clocks（3:2 の先頭）**、長さは **4041 clocks**、Offset は0。入力にあった2ノートは保存版にもある。追試で同じ場所への追加を2回再現し、解放点を移した場合の長さと OLE に入った場合の違いを記録した。 [OLE ドラッグとノート追加の追試](seg-14-trigger-ole-routing.md) [N-D](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/N-D.sgp) · [K-D-4](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-D-4.sgp) · [K-D-8](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/saved/K-D-8.sgp)

![通常コピーで Sequence に解放。下段が淡い黄色になる](figures/trigger-mod-16-outside-plain.jpg)

![Ctrl ビットで Sequence に解放した直後。下段が淡い黄色で、ステータスバー左側に Note の表示](figures/trigger-mod-17-outside-ctrl.jpg)

![Shift ビットで同じ Sequence の位置に解放した回](figures/trigger-mod-18-outside-shift.jpg)

## メッセージと保存の確認範囲

診断用のローカルコピーでは Segment Designer の COM 呼び出しをインストール済み版と同一ハッシュの OCX に転送し、対象ウィンドウの指定座標で始まった操作だけ `MK_CONTROL`（8）と `MK_SHIFT`（4）を指定した。12条件すべてで対象の左押下と、捕捉したまま移動したメッセージの指定値を記録した。C・D の各2条件と修飾なしの A ではボタン解放も同じフックで記録した。他の7条件では解放がこのフックに現れず、標準矢印以外のカーソルは B の解放後の標本に現れた。キー状態の採取では Ctrl・Shift とも非押下。実キーを保持した場合と OLE 内部で渡るキー状態は測定が残っている。 [メッセージ記録](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/app/modifier-messages.csv) · [診断コード](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/tools/trigger_probe.cpp) · [読み込まれたモジュール](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/tools/loaded-modules.json) · [ハッシュ](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/tools/diagnostic-hashes.json)

保存した16件の Trigger について、Segment／Motif の種別、参照、境界フラグ、所属拍と Start Time を照合した。Sequence のイベントは1件の追加を検出した条件を含め、全件を保存から比較した。Tempo・TimeSig・Band の各トラックは16件でバイト一致。Marker の保存サイズは16件で共通に変わったため、ファイル全体の差と Trigger の差はトラック単位で確認した。 [比較結果](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/measurements.json) · [照合手順](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/audit_trigger_gestures.py)

調査後は元の原版コピー1件で Project を閉じ、x50% と View の4項目を確認した。 [復帰時のプロセス](../../../work/original-gui/SEG-14-trigger-modifier-gestures/20261115T221040606Z/captures/99-original-processes.json)

![終了時の View メニュー。調査用の4項目にチェックがある](figures/trigger-mod-19-view.jpg)

