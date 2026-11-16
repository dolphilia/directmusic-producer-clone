# SEG-08　CC 曲線の移動・複数選択・レーン高さ

[調査計画](README.md) · [CC の追加と初回描画](seg-08-cc-curves.md) · [実行記録](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/run.json) · [画像対応表](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/published-figures.json) · [25保存の照合](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親ウィンドウと Segment の子ウィンドウを最大化。Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示。全景1280×752 px、Curve Properties 391×200 px。座標の原点は各画像の左上。青い光と黒い矢印は操作ツールの表示。停止中に観測した。

前回の固定入力を専用コピーにした。TimeSig は4/4、横倍率0.048828125 px/クロック、1小節150 px。第1パートの下に PBend と `CC: 11 Express` が開いている。元の4音のイベントと TimeSig・Bands は全25保存で入力と一致した。 [固定入力](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/inputs/base/Project2/Segment1.sgp) · [入力の照合表](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/fixture.json)

| 曲線 | 開始（クロック） | 長さ（クロック） | 画面の Start → End | Type |
| --- | ---: | ---: | --- | --- |
| PBend | 1,147 | 2,376 | 0 → 3,071 | Linear |
| Expression | 4,032 | 1,741 | 98 → 36 | Sine |

![固定入力。4/4 とピアノロールの下に PBend と Expression](figures/seg-cc-layout-01-input.jpg)

## 曲線を選ぶ範囲と移動する範囲

曲線をクリックすると、そのレーンが淡黄色になり、塗りつぶしは青から赤に変わる。上下端の値と、始点・終点の時刻で囲まれる矩形に黒い四角のハンドルが出る。Expression の塗りつぶしは選択枠の下を越えてレーン下端まで続く。選択時の Status Bar は曲線の開始秒を Curve、その時点の赤い縦線の秒を Offset として表示する。

Expression を選んで Ctrl+E を押し、None で次の操作を順に試した。最初の操作では、選択できた塗りつぶしの下部を横に動かした。次の操作では、同じ曲線の選択枠内を始点と終点にした。横移動のあと、移動済み曲線内で上方向も試した。

| 操作 | 始点 → 終点 | 開始（クロック） | 長さ（クロック） | Start → End |
| --- | --- | ---: | ---: | --- |
| 初期 | — | 4,032 | 1,741 | 98 → 36 |
| [枠の下の塗りつぶし](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/expression-horizontal.sgp) | (506, 508) → (527, 508) | 4,032 | 1,741 | 98 → 36 |
| [黒い枠の内側で水平](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/expression-box-horizontal.sgp) | (496, 489) → (514, 489) | 4,403 | 1,741 | 98 → 36 |
| [移動後の枠内で上へ](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/expression-box-vertical.sgp) | (514, 489) → (514, 479) | 4,403 | 1,741 | 114 → 52 |

水平ドラッグでは枠と曲線が右へ移り、上下ドラッグでは同じ横位置で Sine の上辺が上がる。長さと Sine 形状は維持された。F11 の `Curve(s)` タブでは Start Time、End Time、Duration が Bar・Beat・Grid・Tick の列で表示される。上へ移動した保存の Start は `2・2・4・-13`、End は `3・1・1・0`。 [個々の保存値](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/audit.json)

![Expression の塗りつぶし下部を選択。赤い曲線と黒い枠・ハンドル](figures/seg-cc-layout-02-expression-filled-selection.jpg)

![元の Expression。Sine、Start Value 98、End Value 36](figures/seg-cc-layout-03-expression-source-properties.jpg)

![枠より下の塗りつぶしを右へドラッグ。曲線の位置は同じ](figures/seg-cc-layout-04-expression-below-box-drag.jpg)

![選択枠内 x=496、y=489 を始点にする](figures/seg-cc-layout-05-expression-in-box.jpg)

![枠内で右へ18 px。赤い曲線が右へ移動](figures/seg-cc-layout-06-expression-moved-horizontal.jpg)

![移動した Expression の枠の内側を選ぶ](figures/seg-cc-layout-07-expression-before-up.jpg)

![同じ x で上へ10 px。Sine の上辺が上がる](figures/seg-cc-layout-08-expression-moved-up.jpg)

![時間と値の移動後。114から52、Sine](figures/seg-cc-layout-09-expression-after-moves-properties.jpg)

PBend の枠の内側 (389, 398) をクリックすると、Expression は青に戻り、PBend が赤くなる。 (419, 398) まで30 px 右へドラッグすると、開始が1,147から1,761クロックへ移動。長さ2,376、値0→3,071、Linear は保存上で維持された。PBend の塗りはゼロの中心線から曲線まで。 [PBend の水平移動](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/pbend-horizontal.sgp)

![PBend を選ぶと Expression は青に戻る](figures/seg-cc-layout-10-pbend-in-box.jpg)

![PBend の枠内を右へ30 px。中心線に沿って移動](figures/seg-cc-layout-11-pbend-moved.jpg)

![PBend の移動後。時刻が変わり値は0から3071](figures/seg-cc-layout-12-pbend-moved-properties.jpg)

## 値欄の上限・下限とキー入力の Undo

`PBend Curve Properties` の Start Value に `-9000`、End Value に `9000` を入力した。確定表示は `-8191` と `8191`。生の保存値は1と16,383で、中央値8,192との差が画面表示に対応する。横位置・長さは移動後と同じ。負の区間では中心線の下に、正の区間では上に赤い面が描かれる。Reset 値と Reset Duration のレコードも照合した。 [PBend 境界の保存](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/pbend-value-bounds.sgp)

![Start Value に -9000 を入力した後の -8191](figures/seg-cc-layout-13-pbend-low.jpg)

![End Value に9000を入力した後の8191](figures/seg-cc-layout-14-pbend-bounds.jpg)

![PBend の上下限。中心線を境に塗りつぶしが下側から上側へ](figures/seg-cc-layout-15-pbend-bounds-rendered.jpg)

続いて移動済み Expression に F11。Start Value の114を選び、数字キーで `2`、`0`、`0`、Tab。表示は127。End Value へ `-30` をキー入力して Tab を押すと0。編集後のSineはレーンの上端から下端まで届く。Properties を閉じて保存し、Ctrl+Z の回数ごとに確認すると、Start Value 入力途中の20と2が復元された。以下は数字を1キーずつ入力したときの履歴。

| 保存時点 | Start Value | End Value |
| --- | ---: | ---: |
| [上限と下限を入力後](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/expression-value-bounds.sgp) | 127 | 0 |
| [Ctrl+Z 2回後](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/expression-undo-two-values.sgp) | 20 | 52 |
| [Ctrl+Z 3回後](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/expression-undo-three-values.sgp) | 2 | 52 |
| [Ctrl+Z 4回後](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/expression-undo-four-values.sgp) | 114 | 52 |

![Start Value に200を入力した後の127](figures/seg-cc-layout-16-expression-high.jpg)

![End Value に -30 を入れた後の0](figures/seg-cc-layout-17-expression-bounds.jpg)

![入力後に2回 Undo。開始値20、終点52の形](figures/seg-cc-layout-18-expression-undo-two.jpg)

![3回目の Undo。開始値2、終点52](figures/seg-cc-layout-19-expression-undo-three.jpg)

![4回目の Undo。開始値114、終点52に復元](figures/seg-cc-layout-20-expression-undo-four.jpg)

## 同じレーンの2曲線を選択・移動・反転

元の SGP に2本目の Expression だけを追加した別コピー。初期状態では1本目が下降する Sine、2本目が上昇する Sine。Expression の空セル (455, 452) から (711, 522) へ矩形選択すると、2本とも赤い塗りと黒いハンドルが付く。上段 PBend とノートは青。F11 は2本に共通の Type `Sine`、Start の Beat 2・Grid 2・Tick 0を表示し、異なる Bar、Start Value、End Value には横線が並んだ。 [複数選択用の入力](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/inputs/multi/Project2/Segment1.sgp)

Properties を閉じて Ctrl+E。2本を選んだまま1本目の枠内 (496, 489) から (514, 489) へ右ドラッグすると、2本の開始が同じ371クロック進んだ。長さはそれぞれ同じ。水平操作の2本目では両端値が1ずつ低下した。続けて F11 の `Flip Horizontal` を押すと、2本とも開始・終了の値が入れ替わり、赤い面の上辺の傾きが反転した。

| 保存時点 | 1本目の開始／長さ | 1本目の値 | 2本目の開始／長さ | 2本目の値 |
| --- | --- | --- | --- | --- |
| 入力 | 4,032／1,741 | 98 → 36 | 7,104／1,596 | 35 → 107 |
| [2本の移動](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/multi-expression-move.sgp) | 4,403／1,741 | 98 → 36 | 7,475／1,596 | 34 → 106 |
| [Flip Horizontal](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/multi-expression-flip.sgp) | 4,403／1,741 | 36 → 98 | 7,475／1,596 | 106 → 34 |

開始・長さはクロック。PBend・ノートのデータはこの操作列の保存で同じ。Delete を押すと Expression の2本が同時に消え、空の Expression レーンと PBend が表示された。Ctrl+Z 1回で反転後の2本を復元。 [削除後](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/multi-expression-deleted.sgp) · [Undo 後](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/multi-expression-undo-delete.sgp)

![同じ Expression レーンに向きの違う2曲線](figures/seg-cc-layout-29-multi-input.jpg)

![空セルからの矩形選択。2本に黒い枠と赤い塗りつぶし](figures/seg-cc-layout-30-multi-rectangle.jpg)

![共通値を表示し、異なる Bar や開始・終了値は横線](figures/seg-cc-layout-31-multi-properties.jpg)

![1本の枠内からの水平ドラッグで2本とも右へ](figures/seg-cc-layout-32-multi-moved.jpg)

![移動後の2本。共通するグリッドと Tick が表示される](figures/seg-cc-layout-33-multi-moved-properties.jpg)

![Flip Horizontal の直後。両曲線の傾きが反転](figures/seg-cc-layout-34-multi-flipped.jpg)

![Delete 後。Expression レーンは空、PBend は青](figures/seg-cc-layout-35-multi-deleted.jpg)

![Ctrl+Z 1回で反転後の2本が戻る](figures/seg-cc-layout-36-multi-delete-undo.jpg)

Expression の空セルで Ctrl+A を押すと、そのレーンの2本が赤くなり、PBend は青。先にある曲線の右上ハンドル付近をクリックするとその1本が赤で、もう1本が青になる。選択枠は四隅と辺の中央に黒い四角を表示する。上辺中央と右辺中央にポインターを置いた画像も採取した。操作ツールの矢印が重なるため、各ハンドルの原版カーソルの形と押下中の破線は判別待ち。PBend をクリックすると、PBend が赤、Expression は2本とも青になった。

![Expression で Ctrl+A。レーン内の両方が赤](figures/seg-cc-layout-37-multi-select-all.jpg)

![先にある曲線の右上ハンドル近くをクリック](figures/seg-cc-layout-38-expression-right-top-handle.jpg)

![選んだ曲線の上辺中央にポインター](figures/seg-cc-layout-39-expression-top-handle.jpg)

![選んだ曲線の右辺中央にポインター](figures/seg-cc-layout-40-expression-right-handle.jpg)

![PBend に切り替えると2本の Expression は青](figures/seg-cc-layout-41-multi-switch-lane.jpg)

## レーンの仕切りと開閉

元の2曲線の別コピーで、黒い境界線を画面の右寄りの暗い画素列から照合した。ピアノロールの下線の上側は y=361、PBend と Expression の境界は y=443、Expression の下線は y=525。両レーンの線間は82 px。

| 開始 → 終了 | 記録した操作結果 |
| --- | --- |
| (220, 443) → (220, 487) | ラベル側。Expression の行が淡黄色、境界 y=443 |
| (704, 442) → (704, 487) | 時間領域側。赤い縦線が x=704 に移動、境界 y=443 |
| (187, 442) → (187, 490) | 左の細い仕切りで左右矢印、境界 y=443 |
| (218, 524) → (218, 570) | Expression のラベル側下端。下線 y=525 |
| Expression の右端 (1247, 453) | 2レーンが1行の `CC` と `PB, Expr` になり、下線は y=383 |
| 要約行 (510, 370) をダブルクリック | 両レーンが開き、境界 y=443・下線 y=525へ戻る |

各境界ドラッグ後の `cvsu` は PBend 80・Expression 80。マイナスを押した保存では第1パートの `cvau` が1、再展開した保存は0。2曲線と両高さは開閉で同じだった。 [境界の画素計測](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/lane-borders.json) · [計測手順](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/measure-lanes.ps1) · [折りたたみ保存](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/height-collapsed.sgp) · [再展開保存](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/height-reexpanded.sgp)

![PBend のラベル側下端でのクリック](figures/seg-cc-layout-21-pbend-label-border.jpg)

![ラベル側の下端を下へ。Expression の行がアクティブ](figures/seg-cc-layout-22-pbend-label-border-drag.jpg)

![時間領域側の境界を下へ。赤い現在位置線が移る](figures/seg-cc-layout-23-pbend-time-border-drag.jpg)

![左の細い仕切りでは左右矢印が見える](figures/seg-cc-layout-24-pbend-gutter-cursor.jpg)

![左の仕切りで下方向にドラッグした後の画面](figures/seg-cc-layout-25-pbend-gutter-drag.jpg)

![Expression ラベル側の下端を下へドラッグした後](figures/seg-cc-layout-26-expression-border-drag.jpg)

![Expression 右端のマイナスで、PB と Expr の1行になる](figures/seg-cc-layout-27-ordinary-collapsed.jpg)

![要約行をダブルクリックして2レーンを再展開](figures/seg-cc-layout-28-ordinary-reopened.jpg)

### 保存値の高さだけを変えた対照

境界ドラッグの試行に続いて、2曲線の固定入力を複製し、`cvsu` の PBend の高さを128、Expression を52にした。原版で開くとピアノロールの下線は y=361、レーン間の線は y=491、Expression 下線は y=545。線間は130・54 pxで、保存上の各高さに2 pxを加えた間隔と一致する。曲線の x 位置は保持され、PBend の中心線と塗りの高さ、Expression の塗りの高さが変わった。 [高さを変えた入力](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/inputs/height-control/Project2/Segment1.sgp) · [対照の生成手順](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/prepare.py)

低い Expression を (490, 524) から (490, 514) へ10 px上げると、開始4,032から4,035、値98→36から122→61。別の始点 (496, 522) から10 px上げた試行も同じ保存値で、間の Ctrl+Z では元の開始と端点値が復元された。通常の高さ80・Snap None の10 pxでは開始・終点の値がともに16増え、高さ52・Snap Grid の試行では24と25増えた。Snap は保存した segd の値で照合した。横方向の操作量が0の試行でも3クロック差が記録された。 [1回目の上移動](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/height-control-expression-up.sgp) · [Undo 時の保存](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/height-control-expression-undo.sgp) · [2回目の上移動](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/height-control-short-up.sgp)

この対照でも Expression の右端のマイナスを押すと要約行になり、開き直すと130・54 pxに戻った。高さの異なる見た目は SGP の設定で確認できた。原版 UI から個別の高さを設定する入口は今回の境界操作の範囲では未特定。 [折りたたみ保存](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/height-control-collapsed.sgp) · [再展開保存](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/saved/height-control-reexpanded.sgp)

![保存値を128と52にした対照。PBend が高く Expression が低い](figures/seg-cc-layout-42-height-control.jpg)

![低い Expression で上へ10 px ドラッグ](figures/seg-cc-layout-43-height-short-up.jpg)

![対照でもマイナスで PB, Expr の1行になる](figures/seg-cc-layout-44-height-control-collapsed.jpg)

![対照を再展開。2種類の高さで戻る](figures/seg-cc-layout-45-height-control-expanded.jpg)

## 別プロセスでの再読込

通常終了し、Producer のプロセスが0になったことを確認して同じ EXE を起動した。高さを変えた折りたたみ済みのコピーは要約行の状態で開く。ダブルクリックで再展開すると線間130・54 px、Expression のF11は開始 Tick 3、Start 122、End 61を表示。開閉表示を変更後の終了確認では `No All` で、再読込用の SGP を維持した。

反転後に Delete と Undo を行った別コピーも続けて開いた。元の PBend と2本の青い Expression が表示され、選び直して F11 で1本目36→98、2本目106→34を確認。両再読込用ファイルの SHA-256 は対応する保存と一致した。 [高さの再読込用](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/session/cold-height/Project2/Segment1.sgp) · [2曲線の再読込用](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/session/cold-multi/Project2/Segment1.sgp)

![通常終了のあと別プロセスで起動](figures/seg-cc-layout-46-restart.jpg)

![保存した折りたたみ状態を別プロセスで復元](figures/seg-cc-layout-47-cold-height-folded.jpg)

![別起動で再展開。高さと短い Expression を保存値から復元](figures/seg-cc-layout-48-cold-height-expanded.jpg)

![低いレーンで動かした Expression。122から61、Start Tick 3](figures/seg-cc-layout-49-cold-height-properties.jpg)

![再展開後に Project を閉じると保存確認](figures/seg-cc-layout-50-cold-display-prompt.jpg)

![別起動で反転後の2曲線を再読込](figures/seg-cc-layout-51-cold-multi.jpg)

![第1の Expression。36から98](figures/seg-cc-layout-52-cold-multi-first.jpg)

![第2の Expression。106から34](figures/seg-cc-layout-53-cold-multi-second.jpg)

最後は Project を閉じ、View のチェック4項目と応答する1プロセスを確認した。次の試験で CC の発音、直接切替と停止後の Reset を録音した。後続試験で枠内の四方向矢印と、移動・伸縮の解放処理前に出る点線枠を記録した。レーンの個別高さを変更する UI は継続調査の対象。 [確定前の描画と境界](seg-07-08-drag-viewport.md) [CC の発音と Reset](seg-08-cc-playback-reset.md) [実行記録](../../../work/original-gui/SEG-08-cc-drag-selection-height/20261115T071340044Z/run.json) · [調査計画](README.md)

![最後の View のチェック4項目](figures/seg-cc-layout-54-final-view.jpg)

![Project を閉じた待機画面](figures/seg-cc-layout-55-final-idle.jpg)
