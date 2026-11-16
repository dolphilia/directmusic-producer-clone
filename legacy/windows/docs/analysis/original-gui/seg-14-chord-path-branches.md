# SEG-14　Chord Path の複数分岐と接続の復元

[調査計画](README.md) · [1経路の固定長・可変長と Cadence](seg-14-chord-path.md) · [比較素材](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/fixture.json) · [原版保存と生成結果](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/measurements.json)

2026-11-16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900。画面はスクリーンキーボードより下の1166×352 px。座標は親ウィンドウの左上が原点。太い矢印と青い光は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。

## 画面で2本目の経路をつなぐ

元の ChordMap は開始 **1BM**、中間 **2DM**、終了 **2CM**。第2小節で 2DM の下に別の中間コード **2EM** を置いた素材を開いた。1BM → 2DM → 2CM は前回保存した経路。1BM の左に緑の開始印、2CM の左に赤の終了印がある。2EM は両側の接続が空の状態から始めた。 [元の固定長 ChordMap と生成手順](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/prepare_chord_branches.py)

1. 1BM の右端にある2個の小さいボックスのうち、下にある空きボックス（344, 167）を 2EM の本体（405, 278）までドラッグする。1BM から線が増え、接続直後の線が赤く選択される。次に使える小さいボックスが右端の下に出る。
2. 2EM の右端の空きボックス（439, 280）を 2CM 本体（501, 274）までドラッグする。新しい線が赤、先に引いた線が黒になる。
3. F11 で Properties を出した後、1BM から2EMへ向かうボックスをクリックすると **Connection Properties** に切り替わる。**Connection Weight 50**。固定長の **Min Beats / Max Beats** は灰色。
4. 保存後、始点に増えた空きボックスをグリッドの空白までドラッグした。線の本数、接続先、保存上の重みと拍数が維持された。

![追加前。1BM と2DMだけがつながり、2EM は下の行に置かれている](figures/chord-branches-01-u-map-document-0.jpg)

![1BM の空きボックスから2EM へ接続した直後。線は赤](figures/chord-branches-02-u-start-to-e-after-0.jpg)

![2EM から2CMへ接続。新しい線の色が赤に変わる](figures/chord-branches-03-u-both-paths-complete-0.jpg)

![F11 で最初に出た Chordmap Properties](figures/chord-branches-04-u-second-branch-f11-1.jpg)

![使用中のボックスを選ぶと Connection Properties](figures/chord-branches-05-u-connection-properties-1.jpg)

![空いている位置にドロップした後。分岐の線を保持](figures/chord-branches-06-u-after-empty-0.jpg)

原版で保存した始点からの順は **2DM、2EM**。2本とも重み50、前半と後半は各4拍。再起動前に作業ファイルと保存版のハッシュを照合した。同じパスの Project を別プロセスで開くと、両経路の位置と接続が表示され、保存し直した節点・接続先・順序・重み・拍数が一致した。再読込後の3回の中間コードは **2DM、2EM、2EM**。 [接続直後の保存](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/U-connected.cdp) · [空白へのドロップ後](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/U-empty-drop.cdp) · [別起動後の保存](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/R-reopen-native.cdp)

ドラッグ操作と並行して画面取得を要求した回も、保存されたフレームには接続後の線と空きボックスが出ていた。追試で、押下中に Arrow を採取し、解放処理の前に空き端子や接続済み端子から伸びる仮線を取得した。 [接続端子とドラッグ中の表示](seg-14-chord-path-drag-preview.md) [取得記録](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/captures/U-drag-attempt.json)

![別起動で開いた Chordmap1。2本の経路を復元](figures/chord-branches-07-r-reopen-map-document-0.jpg)

![接続した同じ起動で Compose Chords を実行](figures/chord-branches-08-u-edit-run01-result-0.jpg)

![別起動での生成。2DM の結果](figures/chord-branches-09-r-reopen-run01-result-0.jpg)

![別起動での生成。2EM の結果](figures/chord-branches-10-r-reopen-run02-result-0.jpg)

## Compose Chords の条件

**Segment2** の Signposts は 4/4 で第2小節 F、第3小節 1、第5小節 F。第5小節の Cadence はオフ。第3小節の1BMから第5小節の2CMまでは8拍。4拍＋4拍の固定長では、内側のコードが入る位置は第4小節の先頭（9216 tick）。

比較用の ChordMap を個別に複製し、同じ2つの中間コードで、始点からの重みと保存上の接続順を変えた。固定長の長経路では 2DM 側だけ終点を第4小節に置くため計12拍。可変長では 2DM 側の前半を3拍、2EM 側の前半を5拍とし、両方とも後半は1〜8拍。重みを個別に示していない後半の線は50。

Segment2 エディターの **Signposts 見出し右端の Compose Chords** をクリック。各回の生成結果を保存した後、**Ctrl+Z** で戻して再び保存し、次の試行を行った。Undo後のコードと Signpost レコードを共通の入力と照合した。重みの組は2DM・2EMの順。各回のリンクには中間コードと挿入位置（tick）を示す。

| 条件 | 2DM | 2EM | 中間コードなし | 原版で保存した各回 |
| --- | ---: | ---: | ---: | --- |
| 画面から追加した版 | 1 | 0 | 0 | [01 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/U-edit-run01.sgp) |
| 追加した版を別起動で再読込 | 1 | 2 | 0 | [01 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/R-reopen-run01.sgp) · [02 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/R-reopen-run02.sgp) · [03 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/R-reopen-run03.sgp) |
| 固定・50/50・2DM→2EM | 4 | 2 | 0 | [01 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/A-equal-run01.sgp) · [02 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/A-equal-run02.sgp) · [03 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/A-equal-run03.sgp) · [04 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/A-equal-run04.sgp) · [05 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/A-equal-run05.sgp) · [06 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/A-equal-run06.sgp) |
| 固定・50/50・2EM→2DM | 4 | 2 | 0 | [01 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/B-reverse-run01.sgp) · [02 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/B-reverse-run02.sgp) · [03 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/B-reverse-run03.sgp) · [04 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/B-reverse-run04.sgp) · [05 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/B-reverse-run05.sgp) · [06 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/B-reverse-run06.sgp) |
| 固定・95/5 | 8 | 0 | 0 | [01 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/C-heavy-D-run01.sgp) · [02 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/C-heavy-D-run02.sgp) · [03 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/C-heavy-D-run03.sgp) · [04 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/C-heavy-D-run04.sgp) · [05 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/C-heavy-D-run05.sgp) · [06 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/C-heavy-D-run06.sgp) · [07 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/C-heavy-D-run07.sgp) · [08 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/C-heavy-D-run08.sgp) |
| 固定・5/95 | 1 | 7 | 0 | [01 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/D-heavy-E-run01.sgp) · [02 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/D-heavy-E-run02.sgp) · [03 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/D-heavy-E-run03.sgp) · [04 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/D-heavy-E-run04.sgp) · [05 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/D-heavy-E-run05.sgp) · [06 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/D-heavy-E-run06.sgp) · [07 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/D-heavy-E-run07.sgp) · [08 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/D-heavy-E-run08.sgp) |
| 固定・50/0 | 2 | 0 | 0 | [01 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/E-D-only-run01.sgp) · [02 2DM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/E-D-only-run02.sgp) |
| 固定・0/50 | 0 | 2 | 0 | [01 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/F-E-only-run01.sgp) · [02 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/F-E-only-run02.sgp) |
| 固定・0/0 | 0 | 0 | 2 | [01 なし](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/G-zero-run01.sgp) · [02 なし](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/G-zero-run02.sgp) |
| 固定・95/5・2DM 側12拍 | 0 | 3 | 0 | [01 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/H-fixed-long-run01.sgp) · [02 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/H-fixed-long-run02.sgp) · [03 2EM・9216](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/H-fixed-long-run03.sgp) |
| 可変・50/50 | 3 | 3 | 0 | [01 2DM・8448](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/I-variable-run01.sgp) · [02 2EM・9984](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/I-variable-run02.sgp) · [03 2EM・9984](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/I-variable-run03.sgp) · [04 2EM・9984](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/I-variable-run04.sgp) · [05 2DM・8448](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/I-variable-run05.sgp) · [06 2DM・8448](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/I-variable-run06.sgp) |
| 可変・0/50 | 0 | 2 | 0 | [01 2EM・9984](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/J-variable-E-run01.sgp) · [02 2EM・9984](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/J-variable-E-run02.sgp) |

**重み50同士では、保存順を逆にした2条件とも、6回が 2DM、2DM、2EM、2EM、2DM、2DM の順だった。** 原版でそれぞれ保存し直して、2DM→2EM と2EM→2DM の接続順を確認した。2DM・2EMの重みを95/5にすると8回とも2DM、5/95では2EMが7回、2DMが1回だった。 [2DM が先の保存](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/A-equal-native.cdp) · [2EM が先の保存](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/saved/B-reverse-native.cdp)

**片方の重み0**では、残る経路が各2回選ばれた。両方0では2回とも中間コードが空いた。固定長で重み95の2DM 側を12拍にしたとき、3回とも8拍の区間に収まる重み5の2EM が第4小節の先頭に入った。

**可変長の重み50同士**では6回で各3回。2DM は始点から3拍後の **8448 tick（第3小節第4拍）**、2EM は5拍後の **9984 tick（第4小節第2拍）**。2DM 側を0にした2回は2EM が9984 tickだった。この区間の外にあるコードの位置とルート、Signpost の保存値は全49回で一致。Undo 後は共通入力の Chords を復元した。

### 固定・50/50・2DM→2EM

![比較用の Chord Path](figures/chord-branches-11-a-equal-map-document-0.jpg)

![Compose Chords の出力。中間 2DM](figures/chord-branches-12-a-equal-run01-result-0.jpg)

![Compose Chords の出力。中間 2EM](figures/chord-branches-13-a-equal-run03-result-0.jpg)

![Ctrl+Z で戻した Chords 行](figures/chord-branches-14-a-equal-run01-after-undo-0.jpg)

### 固定・50/50・2EM→2DM

![比較用の Chord Path](figures/chord-branches-15-b-reverse-map-document-0.jpg)

![Compose Chords の出力。中間 2DM](figures/chord-branches-16-b-reverse-run01-result-0.jpg)

![Compose Chords の出力。中間 2EM](figures/chord-branches-17-b-reverse-run03-result-0.jpg)

### 固定・95/5

![比較用の Chord Path](figures/chord-branches-18-c-heavy-d-map-document-0.jpg)

![2EM へ向かう線を選んだ状態と重み](figures/chord-branches-19-c-heavy-d-box2-properties-0.jpg)

![始点の上から1本目の Connection Properties](figures/chord-branches-20-c-heavy-d-box1-properties-1.jpg)

![始点の上から2本目の Connection Properties](figures/chord-branches-21-c-heavy-d-box2-properties-1.jpg)

![Compose Chords の出力。中間 2DM](figures/chord-branches-22-c-heavy-d-run01-result-0.jpg)

### 固定・5/95

![比較用の Chord Path](figures/chord-branches-23-d-heavy-e-map-document-0.jpg)

![2EM へ向かう線を選んだ状態と重み](figures/chord-branches-24-d-heavy-e-box2-properties-0.jpg)

![始点の上から1本目の Connection Properties](figures/chord-branches-25-d-heavy-e-box1-properties-1.jpg)

![始点の上から2本目の Connection Properties](figures/chord-branches-26-d-heavy-e-box2-properties-1.jpg)

![Compose Chords の出力。中間 2EM](figures/chord-branches-27-d-heavy-e-run01-result-0.jpg)

![Compose Chords の出力。中間 2DM](figures/chord-branches-28-d-heavy-e-run05-result-0.jpg)

### 固定・50/0

![比較用の Chord Path](figures/chord-branches-29-e-d-only-map-document-0.jpg)

![Compose Chords の出力。中間 2DM](figures/chord-branches-30-e-d-only-run01-result-0.jpg)

### 固定・0/50

![比較用の Chord Path](figures/chord-branches-31-f-e-only-map-document-0.jpg)

![Compose Chords の出力。中間 2EM](figures/chord-branches-32-f-e-only-run01-result-0.jpg)

### 固定・0/0

![比較用の Chord Path](figures/chord-branches-33-g-zero-map-document-0.jpg)

![始点の上から1本目の Connection Properties](figures/chord-branches-34-g-zero-box1-properties-1.jpg)

![始点の上から2本目の Connection Properties](figures/chord-branches-35-g-zero-box2-properties-1.jpg)

![Compose Chords の出力。中間 なし](figures/chord-branches-36-g-zero-run01-result-0.jpg)

### 固定・95/5・2DM 側12拍

![比較用の Chord Path](figures/chord-branches-37-h-fixed-long-map-document-0.jpg)

![Compose Chords の出力。中間 2EM](figures/chord-branches-38-h-fixed-long-run01-result-0.jpg)

### 可変・50/50

![比較用の Chord Path](figures/chord-branches-39-i-variable-map-document-0.jpg)

![Chordmap Properties の Variable](figures/chord-branches-40-i-variable-edit-mode-1.jpg)

![始点の上から1本目の Connection Properties](figures/chord-branches-41-i-variable-box1-properties-1.jpg)

![始点の上から2本目の Connection Properties](figures/chord-branches-42-i-variable-box2-properties-1.jpg)

![Compose Chords の出力。中間 2DM](figures/chord-branches-43-i-variable-run01-result-0.jpg)

![Compose Chords の出力。中間 2EM](figures/chord-branches-44-i-variable-run02-result-0.jpg)

![Ctrl+Z で戻した Chords 行](figures/chord-branches-45-i-variable-run01-after-undo-0.jpg)

### 可変・0/50

![比較用の Chord Path](figures/chord-branches-46-j-variable-e-map-document-0.jpg)

![Chordmap Properties の Variable](figures/chord-branches-47-j-variable-e-edit-mode-1.jpg)

![始点の上から1本目の Connection Properties](figures/chord-branches-48-j-variable-e-box1-properties-1.jpg)

![始点の上から2本目の Connection Properties](figures/chord-branches-49-j-variable-e-box2-properties-1.jpg)

![Compose Chords の出力。中間 2EM](figures/chord-branches-50-j-variable-e-run01-result-0.jpg)

## 終了時の状態

試験用 Project と原版コピーを通常終了した。開始時の原版コピーを1件開き直し、Project を閉じた状態、x50%、View の調査用4項目、元のウィンドウ位置と最大化に戻した。 [開始時のプロセス](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/captures/00-original-processes.json) · [終了時のプロセス](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/captures/99-original-processes.json) · [終了時のウィンドウ](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/captures/final-windows.json)

掲載画面 51 枚、Compose Chords 49 回。 [画面の対応とハッシュ](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/published-figures.json) · [生成・保存・起動の照合](../../../work/original-gui/SEG-14-chord-path-branches/20261115T190743772Z/audit.json)

![終了時の View。調査用4項目](figures/chord-branches-51-97-final-view-1.jpg)
