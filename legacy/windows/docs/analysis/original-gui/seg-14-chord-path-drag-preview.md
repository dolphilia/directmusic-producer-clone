# SEG-14　Chord Path の接続端子とドラッグ中の表示

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900、Windows 11 25H2、96 DPI。編集画面は1166 × 352 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示した。図の座標は親ウィンドウ左上が原点。太い矢印と青い光は撮影ツールの位置表示。 [調査計画](README.md) · [前回の複数分岐と再読込](seg-14-chord-path-branches.md)

## 入力と接続ボックス

Fixed モードの比較用 Project2 を毎回複製した。グリッドには緑の開始印がある **1BM**、第2小節の **2DM** と **2EM**、赤の終了印がある **2CM** を配置。初期接続は **1BM → 2DM**（重み37）と **2DM → 2CM**（重み62）。各接続の保存上の Min Beats と Max Beats はともに4。2EM は接続なし。右の Signpost 表、ノードの位置、拍子を全試行で共通にした。 [比較素材と座標](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/fixture.json) · [入力の作成手順](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/prepare.py)

1BM の右端の小矩形は、上が接続済みで、下が空き。検証に使った内側の点は上が `(344, 160)`、下が `(344, 167)`。初期状態では 2DM → 2CM の選択線が赤く、その端子が黄色い。グリッドがフォーカスを得たフレームでは、背景が灰色から淡い黄色に変わり、押下した位置に細い赤の縦線が出た。

![開いた直後。1BMには小さい接続ボックスが2つあり、2DMから2CMへの接続が赤い](figures/chord-drag-01-initial.jpg)

## 空き端子から引く

1. 1BM の下側の空き端子から、第2小節で 2DM の下にある 2EM の本体 `(405, 278)` まで左ドラッグする。解放処理の前は、空き端子からポインター付近まで細く暗い仮線が出る。既設の2本は黒く表示された。
2. 解放すると仮線が消え、線の右端が 2EM の本体左縁に接続される。新しい線が赤く選択され、接続済み端子の下に次の空き端子が増える。1BM の接続の保存順は **2DM（37）、2EM（50）**。2DM → 2CM の62も保存された。
3. 別の複製で空き端子を空白 `(557, 239)` へドラッグした。解放処理の前は空白のポインターまで仮線が出た。解放後に仮線が消え、端子は引き続き空いている。 [2EM へ追加後](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/saved/N-new-valid.cdp) · [空白で解放後](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/saved/N-new-blank.cdp)

![解放処理の前。1BMの下端子から2EMの本体上のポインターへ仮線が伸びる](figures/chord-drag-02-new-preview.jpg)

![通常版で解放した後。2EMへの線は赤く、その下に次の空き端子が出る](figures/chord-drag-03-new-added.jpg)

![空き端子を空白まで引いた解放処理前。仮線がグリッドを斜めに横切る](figures/chord-drag-04-new-blank-preview.jpg)

![空白で解放した後。仮線が消え、元の2本が表示されている](figures/chord-drag-05-new-blank-after.jpg)

## 接続済み端子から引く

### 別のコードへつなぎ替える

1BM の上側の接続済み端子から **2EM** 本体へ左ドラッグ。解放処理の前は、現在の 2DM への線が赤いまま、同じ端子からポインターへ別の細い仮線が伸びる。解放後に赤い線の終点が 2EM へ移り、2DM への線が消える。1BM の接続は1本で、接続ボックスは使用中1個と空き1個。F11 の **Connection Properties** で重みは **37**、固定長で無効になっている Min Beats と Max Beats は空欄に見える。保存内の拍数欄はいずれも4だった。 [原版保存](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/saved/N-redirect-valid.cdp)

![解放処理の前。2DMへの赤い既設線と2EMのポインターへ伸びる暗い仮線](figures/chord-drag-06-redirect-preview.jpg)

![通常版で解放した後。2EMに赤い線がつながり、2DMへの旧接続が消えた](figures/chord-drag-07-redirect-after.jpg)

![付け替えた線のConnection Properties。Connection Weightは37](figures/chord-drag-08-redirect-properties.jpg)

### 空白、元の接続先、後方にあるコードへ引く

| 押下と解放 | 解放後の画面と保存 |
| --- | --- |
| 1BM の上端子 → 空白 `(557, 239)` | 2DM への既設線が赤く選択される。両方の既設線の接続先、重み、拍数は入力と一致。 [保存](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/saved/N-redirect-blank.cdp) |
| 1BM の上端子 → 元の接続先 2DM `(405, 220)` | **Chordmap Designer** が **Multiple connections between chords are not allowed.** を表示。OK の後も 2DM への接続が残る。 [保存](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/saved/N-redirect-same.cdp) |
| 1BM の下の空き端子 → 既設線がある 2DM `(405, 220)` | 同じ警告が表示される。OK の後も1本のまま。 [保存](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/saved/N-new-duplicate.cdp) |
| 2DM の上端子 `(439, 217)` → 左側にある 1BM `(308, 163)` | 2DM → 2CM の選択線が残る。この回は警告が出なかった。保存した接続先、重み、拍数は入力と一致。 [保存](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/saved/N-existing-back.cdp) |

同じ接続先へ戻す操作では、古い赤い線と、端子から 2DM 上のポインターへ伸びる仮線が解放処理の前に同時に見えた。接続済み端子から空白へ引いた回と、2DM から左へ引いた回では、解放処理の前のフレームに仮線を確認できなかった。仮線が出ない条件の確定には途中位置の追加採取が必要。空き端子から既存の接続先へ向けた回も、解放処理の前のフレームには仮線が写らなかった。

![接続済み端子から空白へ引いた回の解放処理前。採取フレームに仮線は見えない](figures/chord-drag-09-redirect-blank-preview.jpg)

![空白で解放した後。1BMから2DMへの既設線が赤い](figures/chord-drag-10-redirect-blank-after.jpg)

![元の接続先上で解放処理の前。赤い既設線とポインターまでの黒い仮線](figures/chord-drag-11-redirect-same-preview.jpg)

![通常版で元の接続先に戻したときの重複警告。画面キーボードが上部に重なる](figures/chord-drag-12-redirect-same-warning.jpg)

![警告のOKを押した後。元の2DMへの接続を保持](figures/chord-drag-13-redirect-same-cleared.jpg)

![空き端子から既設線の接続先へ引いた回。採取フレームに仮線は見えない](figures/chord-drag-14-new-duplicate-preview.jpg)

![通常版で空き端子から2DMにつなげたときの同じ重複警告](figures/chord-drag-15-new-duplicate-warning.jpg)

![2DMの使用中端子から左の1BMへドラッグした回の解放処理前](figures/chord-drag-16-redirect-back-preview.jpg)

![通常版で左の1BM上に解放した後。2DMから2CMへの赤い線を保持](figures/chord-drag-17-redirect-back-after.jpg)

### 端子の1 px 上を起点にした対照

初回は上側端子を狙って `(344, 156)` を押した。空白 `(557, 239)` に向けた回では、押下位置からポインターまで**点線の選択矩形**が描かれ、矩形に入った 2DM の本体が赤くなった。解放後には矩形が消えた。2EM と 2DM の本体に向けた他の2回も既設の接続は保たれた。この画像で上端子の内側は y=157〜162 付近。端子へ起点を下げて採った結果は上の各節に記載した。 [空白へドラッグした対照の保存](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/saved/N-existing-blank.cdp)

![端子のすぐ上を起点にした回。始点からポインターまで点線の選択矩形が出る](figures/chord-drag-18-adjacent-selection.jpg)

![端子の外から空白に引いた通常版での解放後](figures/chord-drag-19-adjacent-selection-after.jpg)

## ネイティブカーソルと採取方法

通常版で Win32 の `GetCursorInfo`、`GetAsyncKeyState`、`GetGUIThreadInfo` を使い、ウィンドウ上または捕捉中の実カーソルを採取した。10条件で左ボタンが押下されていたサンプルは**各15〜19件**、Producer が捕捉していて押下も観測できたものは**各4〜11件**。いずれも既定の **Arrow**。重複警告が出た2条件では、解放して捕捉が外れた段階で一時的に **Wait** を採取した（元の接続先へ戻す回で20件、空き端子から同じ接続先に向ける回で33件）。 [採取コード](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/tools/cursor_trace_hr.cpp) · [接続先を変更する回の採取値](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/tools/Cursor-redirect-valid/samples.csv) · [空き端子からの重複時の採取値](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/tools/Cursor-new-duplicate/samples.csv)

解放処理の前の図には、診断用コピーでマウス捕捉が続いている時点の `WM_LBUTTONUP` の配送だけを約3.5秒待たせて撮った画面を使った。入力は同じ画面操作を使い、元のメッセージをそのまま処理させた。各図の取得記録は待機開始の約3.10〜3.16秒後で、解放処理の再開より約0.34〜0.40秒前。診断用コピーで読み込んだ Chord Map 本体の SHA-256 はインストール済み版と一致し、10条件すべてで通常版と診断用コピーの保存内のモード、ノード、接続先と順序、重み、拍数、重複警告の有無を照合した。 [照合結果](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/measurements.json) · [解放メッセージ記録](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/app/preview-messages.csv) · [診断コード](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/tools/connection_probe.cpp) · [実行ファイルと OCX のハッシュ](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/tools/preview-hashes.json)

検証後は元の原版コピーを1件だけ起動し、Project を閉じた状態で x50% と View の4項目を確認した。 [復帰後のプロセス](../../../work/original-gui/SEG-14-chord-path-connection-drag/20261115T214558392Z/captures/99-original-processes.json)

![復帰したViewメニュー。Project Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目が有効](figures/chord-drag-20-view.jpg)

