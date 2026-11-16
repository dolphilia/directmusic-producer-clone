# SEG-07 Sequence のノートの高さ、端の操作と試聴

2026-11-16（日本時間）。[重点調査計画](focused-investigation-plan.md#1-ノートの矩形端の操作と試聴音) の第1回。DirectMusic Producer 5.3.0.900 の調査用コピー（PID 8000、EXE SHA-256 `c330bb2ca2c885f4157ec9dce060f64957e33e88192b6547630c2db5f1a65a22`）を使用した。表示は96 DPI、1280×800 px、親子最大化、撮影1280×752 px。座標は本体画像の左上を原点とする。大きな黒い矢印と青い光は操作ツールの表示。保存・操作は今回用に複製した Project で行った。 [実行記録](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/run.json) · [素材とハッシュ](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/fixture.json) · [画像と原本の対応](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/published-figures.json)

## 通常倍率、縦ズームとスクロール

基準画面の1小節は150 px、4/4で3,072クロック。C5 の長音はいずれも768クロックで、幅はおよそ37〜38 px。先頭の C5 の開始384クロックは x≈293、開始3,840クロックは x≈462。この並びの最後に置いた40クロックの C5 は x≈800 に細い縦の点として見える。横位置と幅はこの試料の開始・長さに沿う。

初期倍率で、C5 の青い塗りの最後の行はすべて y=295。Velocity 64 で音高だけ違う D5 と E5 では y=271、247へ上がる。同じ Velocity での3音の高さはすべて6 px、ピッチが1半音上がるごとに底辺が12 px上がる。第1 Sequence のピアノロール全体の下辺は y≈361。矩形は各音高行の下端側にそろう。 [画素の測定値](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/note-heights.json) · [測定コード](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/measure-note-heights.ps1)

| Velocity | 1 | 2 | 32 | 64 | 100 | 126 | 127 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| C5 の青い塗りの高さ（px） | 1 | 1 | 3 | 6 | 9 | 12 | 12 |

![同じ音高と長さの7音。最小値の線から音高行の高さまで青い塗りが伸びる](figures/seg-note-velocity-01-grid.jpg)

第1 Sequence の縦ズームの + を1回押すと、C5 の最後の塗り行は y=299。鍵盤横の上向きスクロール矢印を1回押すと y=315へ移り、D5 と E5 の塗りも鍵盤行に伴って下へ動いた。トラック内のピアノロール下辺はこの試行の前後で y≈361。最小付近は JPEG の色のにじみが1 pxほど出るため、面積の比較は初期倍率の上表を使う。

![縦ズームで音高行と矩形が高くなった直後](figures/seg-note-velocity-06-vertical-zoom.jpg)
![縦スクロール後。ピアノロール下辺を基準にすると各矩形は鍵盤とともに下へ移動](figures/seg-note-velocity-07-vertical-scroll.jpg)

横ズームを右下の + で一段上げると、小節線の間隔が150 pxから187または188 pxに広がった。開始3,840・長さ768クロックの C5 は x462–498 の37 px幅から x508–554 の47 px幅へ変わった。底辺の塗りは両方とも y295。開始10,752・長さ40クロックの短音は x799–800 から x930–932 へ動き、幅は2 pxから3 px。−で戻すと全C5の画素座標は元に戻った。試験前後の SGP の SHA-256 は一致した。 [小節線とノートの画素測定](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/horizontal-zoom/pixel-audit.json) · [素材と INI の復元](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/horizontal-zoom/restored.json)

![横ズーム前。小節線の間隔は150 px](figures/seg-note-velocity-32-horizontal-before.png)

![横ズーム後。C5 の底辺を保ち、左端と幅が変わる](figures/seg-note-velocity-33-horizontal-zoom.png)

## 最小と最大の表示、Properties の補正

C5 のうち開始3,840クロックの Velocity 64 をクリックし、F11 の `Sequence Properties` を開いた。古い編集欄では Ctrl+A で欄の全桁選択を確認できなかった。以降は Home → Shift+End を使い、全桁を `0` と `128` にそれぞれ置換した。入力時点で `1` と `127` に補正され、別欄への移動または Properties の閉鎖後もその値だった。保存した `seqt/evtl` では、対象ノートの Velocity だけが64→1または64→127に変わった。 [保存の照合](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audit.json) · [最小の SGP](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/saved/07-v1-saved.sgp) · [最大の SGP](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/saved/10-v127-saved.sgp)

初期倍率で未選択の最小は青の1 px線。選択した最小も赤い塗りが1 px残る。選択中の最大は赤でほぼ1音高行を埋め、赤の測定部分は11 px。測定した塗りの最下行はどちらも y=295。縦スクロール後の C5 の細線 (310, 315) をクリックすると選択され、F11 で Velocity 1 を確認した。 [最小の線をクリックした後](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/captures/37-min-click-properties-1.jpg)

![0から1に補正された Sequence Properties](figures/seg-note-velocity-03-min-properties.jpg)
![選択した最小 Velocity の赤い塗りが C5 行の下端に1 px残る](figures/seg-note-velocity-04-min-selected.jpg)
![128から127に補正された Sequence Properties](figures/seg-note-velocity-05-max-properties.jpg)
![選択した最大 Velocity のノートは C5 行の高さ近くまで赤い](figures/seg-note-velocity-02-max-selected.jpg)

## ポインターと確定した編集

縦ズーム・縦スクロールの後、開始7,296クロックの C5 を使った。左右端の画像は `GetCursorInfo` で取得した OS のカーソルを BMP から PNG に変換したもの。カーソルが対象へ移りアプリのマウス捕捉が始まる手前と、クリックを終えた後の両方で同じカーソルが出た。左右端は縦線の位置が異なる独自の水平両矢印。上端はハンドルが Windows の標準 `SizeNS`（上下の両矢印）と一致した。上端のカーソル画像は採取時に背景だけが描かれたため、ハンドルのログを根拠にする。中央で四方向矢印も採取した。 [カーソルと捕捉状態の照合](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/operation-audit.json) · [上端の採取ログ](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/captures/cursor-top-edge-click/samples.csv) · [採取コード](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/capture_cursor.py)

| 位置 | ポインター | 操作と保存結果 |
| --- | --- | --- |
| 上端中央付近（648, 305） | 上下の両矢印（`SizeNS`） | (646, 304) → (646, 307)。Velocity 127→115、開始7,296、長さ768、音高C5 |
| 右端（667, 312） | ![縦線が左に付く水平の両矢印](figures/seg-note-velocity-cursor-right.png) | Snap None、(667, 312) → (664, 312)。開始7,296、長さ768→706、終了8,064→8,002 |
| 左端（631, 312） | ![縦線が右に付く水平の両矢印](figures/seg-note-velocity-cursor-left.png) | 右端の試行後、(631, 312) → (634, 312)。開始7,296→7,358、長さ706→644、終了8,002 |
| 本体の内側（645, 312） | 四方向の矢印 | 左端の試行後、(645, 312) → (652, 312)。開始7,358→7,501、長さ644 |

開始・長さ・終了の単位はクロック。左右端と横移動の3操作は Velocity 115、音高 C5 のまま。上端の短い操作後に (640, 306) → (640, 315) と引いた回は、始点で `SizeNS` が出ていたものの捕捉サンプルでは四方向に変わり、保存上は Velocity 115のまま音高だけ C5→B4。Undo で C5 に戻ってから左右端を試した。この入力方法では、始点のポインターと確定した編集が異なる場合があった。 [各操作の保存値](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audit.json) · [上端ドラッグ後](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/saved/18-top-drag-saved.sgp) · [縦移動後](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/saved/20-near-top-drag-saved.sgp)

![短い上端ドラッグの後に開いた Properties。Velocity 115、音高 C5](figures/seg-note-velocity-08-velocity-115.jpg)
![9 px下へ引いた別の回はノートが1音高行下へ移った](figures/seg-note-velocity-09-pitch-move.jpg)
![右端を内側へ引いて長さが短くなった](figures/seg-note-velocity-10-right-in.jpg)
![続けて左端を内側へ引いて開始位置が右に移った](figures/seg-note-velocity-11-left-in.jpg)
![中央を引いた後に矩形全体が右へ移った](figures/seg-note-velocity-12-horizontal.jpg)

## 停止中の試聴音

第1 Sequence の PChannel 1 で鍵盤欄に Piano のラベルが出た作業コピーを使用。Windows の既定再生先から 48 kHz・ステレオ・32 bit float で各操作を録音した。比較は10 ms窓のピークで行い、0.001を超えた区間を集計した。単位はフルスケールを1とするデジタル値。空セルと発音があった各回の入力前は同じ桁の低いレベル。追試の通常再生でも同じ出力経路から音が取れた。 [録音の測定値](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/operation-audit.json) · [測定コード](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audit-operations.py)

| 操作 | その回のピーク | 録音 |
| --- | ---: | --- |
| 未選択の C5 を上端でクリック | 0.18948 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/top-edge-click/output.wav) |
| 横移動後の C5 を選択したまま再クリック | 0.15559 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/body-reclick-selected/output.wav) |
| 本体の横移動 | 0.15559 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/body-horizontal/output.wav) |
| C5→B4 の縦移動 | 0.14629 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/top-edge-nine-pixels/output.wav) |
| 右端の編集 | 0.00567 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/right-edge-in/output.wav) |
| 左端の編集 | 0.06299 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/left-edge-in/output.wav) |
| 上端の短いドラッグ、Velocity 127→115 | 0.06310 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/top-edge-short/output.wav) |
| 空セルをクリック | 0.00012 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/empty-click/output.wav) |
| 先頭からの通常再生 | 0.08266 | [WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/normal-playback/output.wav) |

この条件ではノートの初回選択、再クリック、横・縦移動、端の編集で出力を観測した。空セルのクリックは無操作区間と同程度だった。上端から矩形外まで下に引いた別の回は、解放後にノートが未選択となり、録音の末尾まで音が続いた。上端を短く引いた回は発音と値の変化を確認した。この回では途中の値ごとの再発音を確かめられなかったため、後段で押下を保持したまま入力と録音の時刻を照合した。 [矩形外へ引いた WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/audio/top-edge-down/output.wav) · [操作時刻](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/operations.jsonl)

![空セルをクリックした後。ノートは未選択で、Status Bar は Offset を表示](figures/seg-note-velocity-13-empty-cell.jpg)
![通常再生の対照。Transport は停止ボタンに切り替わり、位置線が進む](figures/seg-note-velocity-14-playback.jpg)

初回は上端の押下・移動・解放を時間的に分けた計測、角と短音のヒット領域、Grid と None の比較、数値編集の録音を追試として残した。今回の作業コピーは通常再生を停止した状態。 [今回の終了画面](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T0649500351917Z/captures/38-paused-investigation-state.jpg)

## 単音の上端ドラッグと数値入力の対照

C5だけの `Segment1.sgp` を複製し、第1 Sequence の PChannel 1・Piano を使用した。開始3,840、長さ768、オフセット0、Velocity 64。Transport 停止中の操作を同じ既定再生先で録音した。前後の通常再生も各1音を取得し、ピークは0.02109と0.02130。空セルのクリックは0.00017。各 WAV を10 ms窓で調べ、ピーク0.001を超えた区間をまとめた。発音した区間の推定基本周波数は約261–267 Hzで、保存した音高は全回で C5（MIDI 60）。 [試験条件](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/run.json) · [WAV、保存値と時刻の照合](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/audit.json) · [解析コード](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/analyze-audition.py)

| 操作 | 開始 → 確定 Velocity | 0.001を超えたまとまり | WAV のピーク |
| --- | --- | --- | --- |
| 未選択の音の本体をクリック | 64 → 64 | 1 | 0.01949 |
| 上端 (480, 290) で押し、同じ位置で放す | 64 → 64 | 1 | 0.05140 |
| (480, 290) → (480, 292) | 64 → 55 | 1 | 0.05145 |
| (480, 291) → (480, 293) | 55 → 46 | 1 | 0.03800 |
| (480, 292) → (480, 290) | 46 → 46 | 1、録音末尾まで継続 | 0.02653 |
| (480, 293) → (480, 292) | 46 → 50 | 1 | 0.02660 |
| Properties の数値欄で 126 を入力、Tab | 50 → 126 | 0 | 0.00018 |
| (480, 286) → (480, 285) | 126 → 127 | 1 | 0.20062 |
| 127 から同じ上向き操作 | 127 → 127 | 1 | 0.20341 |
| 1 pxの線で (480, 295) → (480, 296)、別試行で (480, 294) → (480, 295) | 4 → 4 | 各0 | 0.00020、0.00020 |

上端の編集に成功した回は、開始・オフセット・長さ・音高を保った。最初の上向き2 pxの回は移動先が塗りの外で、解放後に選択が外れた。上向き1 pxの回は塗りの上端で放し、Velocity が増えた。126から上限へ進めた回と127から同じ操作を行った回では、選択色の塗りは y285–295 の11 pxだった。1 pxの線では中央で押して放すと選択できる。下向きに引いた回は本体のカーソルに移り、入る向きの対照でも値4のままだった。保持したまま下限1へ達した結果を後段に記す。 [各操作の生ログ](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/events.json) · [上限へのドラッグの WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/audio/10-edge-up-to-maximum/output.wav) · [上限を越える入力の WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/audio/11-edge-above-maximum-request/output.wav)

数値を変えない押下でも音のまとまりを観測した。値を変えた短い操作と同位置の対照で、録音上の立ち上がりは捕捉解除を採取した時刻の約8–45 ms後。Velocity欄は短い操作中に旧値を示し、解放後の画像と保存値で新しい値を読めた。ループバックの遅延と10 ms窓があるため、この短さでは発音を要求した時点を押下・移動・解放へ割り当てられない。保持したまま段階的・連続的に動かした結果を後段に記す。 [値を変えない操作の WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/audio/03-same-position/output.wav) · [64→55 の WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/audio/04-edge-down-two/output.wav) · [55→46 の WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/audio/06-edge-down-two-again/output.wav) · [数値変更の WAV](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/audio/09-properties-126/output.wav)

![開始時の単音と Velocity 64](figures/seg-note-velocity-17-single-v64.jpg)

![2 px下げた直後。開始・長さと音高を保持して Velocity 55](figures/seg-note-velocity-18-single-v55.jpg)

![もう一段下げた直後の Velocity 46](figures/seg-note-velocity-19-single-v46.jpg)

![塗りの内側へ1 px上げた直後の Velocity 50](figures/seg-note-velocity-20-single-v50.jpg)

![上へ1 px引いて到達した Velocity 127](figures/seg-note-velocity-21-single-v127.jpg)

## ヒット領域と Snap の追試

1280×752 px、96 DPI。座標は本体画像と実画面で一致。C5、長さ768、Velocity 100 の矩形は横に約37 px、赤い塗りは x462–498、y287–295。対象点へ移動し、クリックを終えるまで `GetCursorInfo` と捕捉を記録した。左辺と右辺で取得した独自カーソルは、それぞれ開始位置と長さを変える保存試験と同じハンドル。 [全走査点と捕捉時刻](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/hit-map.json) · [保存値との対照](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/snap-comparison.json)

| 測定点 | 観測したカーソル |
| --- | --- |
| 中央 x480、y286 | 標準 Arrow |
| 中央 x480、y287・288・289 | SizeNS |
| 中央 (480, 292) | 本体移動の四方向 |
| 上角 (462, 287)・(498, 287) | 左角は開始位置、右角は長さ |
| y292、左の x461 と x462・464・466 | x461 では Arrow、3つの内側の点では開始位置 |
| y292、右の x495・498・499 と x500 | x495・498・499 では長さ、x500 では Arrow |
| Velocity 4、中央 x480 の y294・295・296 | 順に Arrow、SizeNS、四方向。y295 は未選択からでも SizeNS |
| Velocity 4、(462, 295)・(498, 295) | 長い矩形と同じ左右端のカーソル |

未選択の Velocity 100 でも y287 の中央と両角、y292 の中央に対応する形が出た。独自カーソルの内訳は x462 左端 `1071910633`、x498 右端 `1018367767`、中央 `142675251`。試験プロセス内のハンドル値であり、別起動では値が変わり得る。

短音は別の作業コピーで開始10,752、長さ40、Velocity 64。青い塗りは x799–800、y290–295。y293 では x798 が Arrow、x799 が開始位置、x800 が SizeNS、塗りの右隣 x801 が長さ、x802 が Arrow。中央 x800 の y294・295 は四方向。上端 (800, 290) → (800, 292) では Velocity 64→55、開始・長さ・オフセット・音高を維持した。Undo で全 Sequence イベントが元の値になった。 [短音の原寸採取と画像範囲](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/captures/short-geometry-baseline/samples.json) · [短音の保存前後と Undo](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/short-note.json)

![幅2 pxの短音の上端を下げた直後。長さ40 Tick、Velocity 55](figures/seg-note-velocity-25-short-v55.jpg)

Snap はコンテキストメニューのチェックで切替を確認した。同じ開始3,840、長さ768、Velocity 100、音高C5で下表の入力を反復。初期の終了は4,608、オフセットは0。開始・終了・長さはクロック。変化のあった各回で Ctrl+Z とファイル保存を行い、全イベントの開始状態への復帰を確認した。 [8試行の座標・値・Undo](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/snap-comparison.json) · [SGP の照合](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/audit.json)

| 同じ軌跡 | Grid | None |
| --- | --- | --- |
| 本体 (480, 292) → (483, 292) | 開始3,840、長さ768 | 開始3,901、長さ768、終了4,669 |
| 左端 (462, 292) → (465, 292) | 開始3,840、長さ768 | 開始3,902、長さ706、終了4,608 |
| 右端 (498, 292) → (495, 292) | 開始3,840、長さ706 | 開始3,840、長さ706 |
| 上端 (480, 287) → (480, 289) | Velocity 91、開始と長さを維持 | 同じ |

![コンテキストメニューに表示された Grid のチェック](figures/seg-note-velocity-22-snap-grid-menu.jpg)

![同じ入口で None を選んだ状態](figures/seg-note-velocity-23-snap-none-menu.jpg)

![None で左端を3 px右へ。開始が変わり、終了を保つ](figures/seg-note-velocity-24-none-left-drag.jpg)

保持中に複数回移動する入力方法として、一時的に Windows のマウス キーを有効にした。既存の Num Lock 条件では、Num Lock がオンでも調査用 Producer に送ったテンキー2でポインターが動かなかった。Num Lock 条件の変更は自動承認レビューで実行前に止まり、チェックを維持した。マウス キーは開始時のオフに戻し、設定画面を閉じた。 [補助入力の試行](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/mouse-keys-trial.json) · [作業素材の復元](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/restoration.json)

## 押したまま値を変えたときの発音

前の単音と同じ C5、開始3,840、オフセット0、長さ768、初期 Velocity 64、PChannel 1 の Piano を使った。従来の診断用コピーと同様に、Producer の実行コードと Sequence Strip の DLL を元のハッシュにそろえた。別の EXE マニフェストで診断 DLL をロードし、左ボタンを押す1件、移動、最終解放1件が同じ Timeline の捕捉に届くようにした。座標は操作ツールから入力し、診断 DLL は途中の解放と重複押下を保留・除去して、保持中に届いた移動に左ボタンのビットを付けた。ログは入力と配信時刻を分けて記録した。物理ボタンと OS の入力状態はログに併記した。 [採取条件と入力ログ](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/run.json) · [PE と DLL のハッシュ](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/fixture.json) · [診断コード](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/tools/sequence_preview.cpp)

### 押下、値の変更、停止、解放

上端中央 x474 をつかみ、同じ捕捉で以下の順に移動した。波形は元の WAV を10 ms窓で読み、各メッセージ前の −150〜−10 ms と、後の +100〜+275 ms のピークを求めた。古い音の余韻が残っていたため、0.001を下回る隙間に加え、減衰後の波形が立ち上がる箇所を照合した。 [押下中の数値と波形](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/held-waveform-events.json) · [段階入力の WAV](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/audio/held-stepped/output.wav)

| 同じ押下中の入力 | 押下からの秒数 | Velocity | 入力前 → 入力後のピーク |
| --- | ---: | ---: | ---: |
| y290 を押す | 0.000 | 64 | 0.00023 → 0.05146 |
| y292 に移動 | 2.137 | 55 | 0.00496 → 0.03796 |
| y294 に移動 | 4.642 | 46 | 0.00283 → 0.02642 |
| y294 のまま移動メッセージを渡す | 7.052 | 46 | 0.00212 → 0.00180 |
| y292 に戻す | 9.629 | 55 | 0.00052 → 0.03797 |
| y292 で解放 | 14.469 | 55 | 0.00058 → 0.00058 |

押下と3回の値の変更で新しい立ち上がりがあり、検出時刻は入力から138–161 ms後。同じ値に留まった間と解放時は新しい立ち上がりを観測しなかった。開始・長さ・音高を維持し、保存した Velocity は55。別の試行では追加の待機と途中の全景撮影を省き、y291からy295まで121–138 ms間隔で1 pxずつ動かした。捕捉中の数値欄に 64 → 60 → 55 → 51 → 46 → 42 が現れた。波形では余韻が重なり、入力ごとの局所的な立ち上がりも採取した。最後の保存値は42。 [短間隔の入力と波形](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/held-dense-events.json) · [短間隔の WAV](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/audio/held-dense/output.wav) · [保存 SGP の照合](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/audit.json)

![捕捉中に上端を2 px下げて、Velocity 55](figures/seg-note-velocity-26-held-v55.jpg)

![押したままさらに2 px下げた時点で、Velocity 46](figures/seg-note-velocity-27-held-v46.jpg)

![連続入力中の Velocity 欄を4倍に拡大。左から64、60、55、51、46、42](figures/seg-note-velocity-30-held-dense-field.png)

![連続入力を解放した画面。Velocity 42](figures/seg-note-velocity-31-held-dense-v42.jpg)

### 下限と上限を越えて引いたとき

別の保持試行で y290 から y321、329、261、260、320 へ順に動かした。Velocity は 64 → 1 → 1 → 127 → 127 → 1。下限の C5 は赤い1 pxの線となり、上限では C5 行のほぼ全高を使った。127に達した直後のピークは0.20319、さらに1 px上へ動かして127のままの区間は新しい立ち上がりがなかった。1に達した直後は前の音の減衰が続き、録音上は Velocity 1 の新しい立ち上がりを分離できなかった。さらに下へ引いて1に留まった場合と、1のまま解放した場合も、新たな立ち上がりは検出しなかった。確定した Velocity 1 を SGP で確認し、Undo で64に戻した。 [上下限試行の WAV](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/audio/held-limits-retry/output.wav) · [上下限の入力・保存・取消し](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/held-trials.json)

![下へ引いた時点で下限1。底辺側の赤い1 pxの線が残る](figures/seg-note-velocity-28-held-v1.jpg)

![同じ捕捉を保って上へ引き、上限127](figures/seg-note-velocity-29-held-v127.jpg)

座標ガード外の y257 に達して捕捉を終了した予備試行も残した。続く試行は y261・260 を使って最後まで採取した。終了後に試験プロジェクトと INI を初期ハッシュへ復元し、通常版で残していた単音の作業ウィンドウも閉じた。 [全掲載画像と原本の対応](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/published-figures.json) · [診断用素材の復元](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/restored.json) · [通常版素材の復元](../../../work/original-gui/SEG-07-note-velocity-audition/20261116T085424018Z/final-restoration.json)
