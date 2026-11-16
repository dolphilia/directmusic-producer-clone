# SEG-07・08　ノートと CC のドラッグ、境界と確定前の描画

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900 の原版コピーを Windows 11、表示スケール100%、解像度1280 × 800 px で使用した。親ウィンドウは最大化して1280 × 752 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。Transport の倍率は `x 50%`。掲載28枚は GUI の画面25枚と原版上のカーソル3枚。各座標は親ウィンドウ画像の左上からの px。大きな黒い矢印と青い光は撮影ツールの目印。 [調査計画](README.md) · [写真の取得元とハッシュ](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/published-figures.json) · [保存と時刻の照合](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/audit.json)

## 共通の素材と操作範囲

`Project2 > Segment1` の最初の Sequence を使用。4/4、小節3,072クロック、右下の横倍率0.048828125 px/クロック、Snap は None。Tempo や再生状態を変えず、停止中に操作した。通常版と撮影用には同じ入力から別々の Project フォルダーを用意した。最初の時間領域の左端は x272、右端は x1259 付近。鍵盤とピアノロールは y160〜360、Expression は y444〜526。 [固定入力](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/inputs/Project2/Segment1.sgp) · [素材の作成手順](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/prepare.py) · [固定入力の構造とハッシュ](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/fixture.json)

| 対象 | 初期の開始／長さ | 初期の見え方 |
| --- | --- | --- |
| ノート A4（MIDI 57） | 16,384／1,408 | x1074〜1142、y306〜314 の青い矩形 |
| 長い A4 の対照 | 16,384／6,000 | x1074 から画面の右端まで見え、残りは時間領域の外 |
| 右側の Expression（CC 11） | 16,384／1,408 | x1074〜1138 付近、98→36 の Sine |
| 左側の Expression（CC 11） | 4,032／1,741 | x471〜556 付近、98→36 の Sine |

![初期画面。右側に A4 と Expression。中央左に別の Expression と Pitch Bend](figures/seg-drag-viewport-01-fixture.jpg)

## 通常版のカーソル

ノートを選択すると青から赤に変わり、白鍵側の帯に淡黄色、Status Bar に `Note` とノートの時刻が現れた。ノート内側の四方向矢印は独自カーソルで、左右端は水平両矢印に短い縦線が付く。右端用では縦線が左、左端用では縦線が右にある。標準の矢印に戻った押下サンプルもある。Windows の `GetCursorInfo`、左ボタン、捕捉状態を並行して記録した。カーソル画像の3枚は OS が報告したハンドルから取得した32 × 32 px の画像。 [ノートのサンプル](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/captures/cursor-notes/samples.csv) · [左右端のサンプル](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/captures/cursor-native-endpoints/samples.csv)

![A4 を選択したときの赤い矩形、淡黄色の帯と Status Bar](figures/seg-drag-viewport-02-note-selected.jpg)

| ノートの内側 | 右端付近 | 左端付近 |
| --- | --- | --- |
| ![四方向矢印](figures/seg-drag-viewport-26-note-center.png) | ![左側に縦線がある水平両矢印](figures/seg-drag-viewport-27-note-right.png) | ![右側に縦線がある水平両矢印](figures/seg-drag-viewport-28-note-left.png) |

Expression を選択すると塗りが赤になり、枠の四隅と辺の中央に黒い四角が出る。枠内では標準の四方向移動 `SizeAll` を観測し、左ボタンが下がっていて Producer が捕捉しているサンプルにもあった。右辺下寄りのハンドルで採った `SizeNWSE`（左上と右下を結ぶ斜め矢印）は、左ボタンが下がった直後の捕捉前にも出た。表に出した右辺の操作はそのハンドルの近傍から行った。ほかのハンドルの形は追試に残す。 [CC のサンプル](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/captures/cursor-curves/samples.csv) · [カーソル識別子](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/captures/cursor-curves/cursors.csv)

## ノートの短いドラッグと左右の伸縮

通常版の右端・下端への短いドラッグでは、対象 A4 の時刻、長さ、音高と横位置は入力と一致した。ピアノロール内の右端手前 x1256、右向きの表示境界を越えた x1267、下端手前 y357、すぐ下の Pitch Bend の y385 を比較した。下の領域へ出ると Pitch Bend のレーンが淡黄色になった。 [右端手前](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/05-note-move-right-in.sgp) · [右のバー側](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/06-note-right-grip-edge.sgp) · [下端手前](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/07-note-move-down-in.sgp) · [Pitch Bend 側](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/08-note-move-down-across.sgp)

![短いドラッグをピアノロール右端手前で終え、A4 が元の位置にある画面](figures/seg-drag-viewport-03-note-short-right.jpg)

![ピアノロール内の下端手前で解放し、A4 の横位置と音高が同じ画面](figures/seg-drag-viewport-04-note-short-down.jpg)

終点を初期のノート矩形内に置いた対照では、終点がどこにあるかによって編集結果が変わった。開始点 x1105 から右端近くへ引くと右端だけが伸び、左端近くへ引くと終了時刻を保ったまま左端が伸びた。x1141 から内部へ左に引いた回は矩形全体が移動した。中央内の別の短い操作では変化がなく、始点のカーソル形だけで各回の結果を予測できるかは未確認。 [通常版と確定前撮影版の保存値](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/audit.json)

| 開始 → 終了 | 開始クロック | 長さ | 終了クロック | 確定直前の撮影 |
| --- | ---: | ---: | ---: | --- |
| 入力 | 16,384 | 1,408 | 17,792 | 赤い元の矩形 |
| (1105, 310) → (1137, 310) | 16,384 | 2,063 | 18,447 | 左端を保ち、赤い右端が伸びる |
| (1105, 310) → (1077, 310) | 15,810 | 1,982 | 17,792 | 右端を保ち、赤い左端が伸びる |
| (1141, 311) → (1123, 311) | 16,016 | 1,408 | 17,424 | 赤い矩形ごと左へ移る |
| (1095, 310) → (1117, 310) | 16,384 | 1,408 | 17,792 | 通常版の保存で照合 |

![右端を伸ばす対照の開始前](figures/seg-drag-viewport-10-note-right-before.jpg)

![右端の伸縮。解放処理前から赤い矩形の右端が移っている](figures/seg-drag-viewport-11-note-right-during.jpg)

![右端の伸縮。解放処理後も伸びた矩形が残る](figures/seg-drag-viewport-12-note-right-after.jpg)

![左端の伸縮。解放処理前の赤い矩形は左へ伸びている](figures/seg-drag-viewport-13-note-left-during.jpg)

![中央へのドラッグで赤い矩形全体が左へ動いた解放処理前の画面](figures/seg-drag-viewport-14-note-move-during.jpg)

## Expression の移動と右ハンドル

通常版の (1098, 491) → (1119, 491) では右側の Expression の開始が16,384から16,814へ移った。右端手前 x1256 では19,620へ移り、曲線の右側が表示範囲からはみ出した。撮影用コピーで同じ座標を使うと、元の赤い面とハンドルが残った状態で、移動先に点線枠と Status Bar の `Start 98, End 36` が出た。解放を処理すると赤い面が移動先に現れ、点線枠と端点値の一時表示が消えた。 [右端まで移動した通常版の保存](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/13-cc-move-right-edge.sgp) · [撮影用の保存](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/20-hold-cc-right.sgp)

![移動前の右側の Expression。赤い塗りと黒いハンドル](figures/seg-drag-viewport-15-cc-before.jpg)

![右端手前で解放処理前。元の赤い曲線、右側の点線枠、Start 98, End 36 が同時に見える](figures/seg-drag-viewport-16-cc-during.jpg)

![右端手前で解放処理後。赤い曲線が右側へ移り、表示範囲で切れる](figures/seg-drag-viewport-17-cc-after.jpg)

右辺のハンドル付近 (1135, 500) → (1158, 490) では、横に伸びる点線枠と `Start 98, End 52` が出た。解放後に開始と開始値を保ったまま長さが1,408から1,782へ、終了値が36から52へ変わった。通常版と撮影用コピーで保存データは一致。レーン下の行へ出る通常版の (1098, 491) → (1098, 536) と、レーン上端の y445 まで動かした撮影用の回では、開始・長さ・両端値を保った。 [通常版の伸縮](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/15-cc-resize-end.sgp) · [撮影用の伸縮](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/25-hold-cc-resize.sgp) · [レーン上端](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/26-hold-cc-top.sgp)

![右辺ハンドル操作の解放処理前。点線枠の右辺と終了値が変わる](figures/seg-drag-viewport-19-cc-end-during.jpg)

![解放処理後の曲線。右端へ伸び、終了側の高さも変わっている](figures/seg-drag-viewport-20-cc-end-after.jpg)

## 表示の端にとどめたときの観測

撮影用コピーは、原版と同じ Sequence Strip の DLL を読み込み、対象のマウス解放メッセージだけをメッセージキュー取得時に差し止め、UI スレッドのタイマーから元のメッセージを渡した。13操作で解放処理を **約2.40秒** 遅らせ、解放がアプリに届く前と後を撮った。遅延中の画像の記録時刻は各待機開始から約1.71〜1.91秒。Windows の左ボタン自体は解放済みで、Producer はマウス捕捉を維持していた。ノートの伸縮2方向・移動、Expression の右端移動・伸縮は、同じ座標の通常版と撮影用コピーで、保存したノートと曲線・横位置が一致した。 [診断コード](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/tools/sequence_preview.cpp) · [試験用アプリの準備とハッシュ](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/tools/component-hashes.json) · [境界のメッセージログ](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/captures/diagnostic-boundaries.csv) · [ノート伸縮のログ](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/captures/diagnostic-note-resize.csv)

| 端での試行 | 解放がアプリに届く前 | データとスクロール |
| --- | --- | --- |
| 短い A4、(1103, 310) → (1256, 310) | 選択の赤が消え、元の A4 は青。開始点から右へ細い点線 | A4 は入力と一致。横位置0 |
| 短い A4、(1103, 310) → (1103, 357) | 下へ細い点線。元の A4 は青 | A4 と鍵盤の表示位置は同じ |
| 短い A4、(1103, 310) → (1103, 382) | Pitch Bend のレーンが淡黄色 | A4 と鍵盤の表示位置は同じ |
| 長い A4、(1103, 310) → (1256, 310) と x1267 | 右端に見える矩形とルーラーの位置を保持 | 開始16,384・長さ6,000、横位置0 |
| 右側の Expression、x1098 → x1256 と x1267 | 点線枠が右の境界で切れて見える | 開始19,620、19,845。両方の横位置0 |
| 横を手動で進めた状態の左側の Expression、x294 → x269 | 左端に残る赤い面と一部の点線枠 | 開始4,032→3,523。横位置5,017.6 |

![短い A4 の右操作直前。ノートが赤い](figures/seg-drag-viewport-05-note-marquee-before.jpg)

![ピアノロール右端付近、解放処理前。青い A4 と細い点線](figures/seg-drag-viewport-06-note-marquee-right.jpg)

![鍵盤領域の下端付近、解放処理前。細い点線が下へ伸びる](figures/seg-drag-viewport-07-note-marquee-down.jpg)

![鍵盤領域を越えた操作。下の Pitch Bend 行が淡黄色になる](figures/seg-drag-viewport-08-note-cross-lane.jpg)

![画面右端で見切れる長い A4。右端手前の解放処理前も同じ位置](figures/seg-drag-viewport-09-note-long-edge.jpg)

![Expression を右のスクロールバー側まで引いた解放処理前](figures/seg-drag-viewport-18-cc-gutter.jpg)

![横位置5,017.6クロックから左境界を越えて引いた Expression](figures/seg-drag-viewport-21-cc-left.jpg)

手動操作では横つまみを (370, 722) → (454, 722) に動かすと、ルーラーと各レーンの内容が245 px左へ移動し、保存した横位置が0から5,017.6クロックになった。鍵盤側の下矢印 (262, 351) を3回押すと、A4 の描画が y310 から y277 に移った。ルーラー、タイムライン上の x、CC の枠、A4 の保存音高は同じ。短いドラッグと診断用の解放待機では、これらの手動操作に相当するスクロールを観測できなかった。実際の左ボタンを押し続ける条件での自動スクロールと、端まで段階的に移動した場合の挙動は継続項目。 [横つまみ操作の保存](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/30-manual-scroll.sgp) · [鍵盤の手動操作の保存](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/saved/32-piano-scroll.sgp)

![横スクロールバーを手で動かした対照。先頭の小節表示と長いノートの右端が変わる](figures/seg-drag-viewport-22-horizontal-control.jpg)

![鍵盤側の下矢印を3回押した対照。ノートと鍵盤の行が33 px上に動く](figures/seg-drag-viewport-23-vertical-control.jpg)

## 終了時の状態

撮影の間だけ Windows のスクリーンキーボードをオフにし、終了時にオンと画面上の位置を開始時の状態へ戻した。Producer の Project を閉じ、開始時と同じ原版コピー1件、最大化、`x 50%`、View は調査用4項目を確認。調査中の保存データ28件と元入力のハッシュを照合した。 [最終プロセス](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/captures/47-final-processes.json) · [スクリーンキーボード復元](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/captures/45-osk-restored.json) · [検証コード](../../../work/original-gui/SEG-07-08-drag-viewport/20261116T051547461Z/audit.py)

![View のチェック4項目](figures/seg-drag-viewport-24-view.jpg)

![最後の原版コピー。Project を閉じて最大化し、スクリーンキーボードを復元した状態](figures/seg-drag-viewport-25-final.jpg)
