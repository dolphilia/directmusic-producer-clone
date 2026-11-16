# SEG-07　複数ノートの Edit Velocity と Quantize

[調査計画](README.md) · [Snap の4方式と表示端](seg-07-note-snap-viewport.md) · [Sequence Part の作成](seg-06-sequence-parts.md) · [旧環境での Quantize 算術比較](../ui-quantize-original-compare-2026-10-12.md) · [実行記録](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/run.json) · [画像対応表](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/published-figures.json) · [23保存の照合](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示し、親と Segment の子ウィンドウは最大化。画像は全景1280×752 px、Edit Velocity は375×198 px、Quantize は415×206 px。座標の原点は各画像の左上。青い光と黒い矢印は操作ツールの表示。Transport は停止中。

既存の3パートの素材を専用コピーにし、開始位置・長さ・Velocity の違う6音を設定した。PChannel の UI 表示は1、2、10で、SGP のフィールドは0、1、9。4/4、1拍768クロック、横倍率0.048828125 px/クロック。Edit Velocity と Quantize はこの同じ入力から作った別々の Project で試した。 [固定入力](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/inputs/Project2/Segment1.sgp) · [素材生成](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/prepare.py) · [入力の照合表](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/fixture.json)

| PChannel | 音 | 論理時刻＋オフセット | 開始 | 長さ | Velocity |
| ---: | --- | --- | ---: | ---: | ---: |
| 1 | C5 | 480 + 0 | 480 | 300 | 40 |
| 1 | D5 | 1,920 + 77 | 1,997 | 575 | 80 |
| 1 | E5 | 3,840 − 89 | 3,751 | 1,000 | 110 |
| 1 | F5 | 6,912 + 59 | 6,971 | 600 | 126 |
| 2 | A4 | 1,152 + 102 | 1,254 | 500 | 73 |
| 10 | C5 | 5,760 − 63 | 5,697 | 225 | 30 |

時刻と長さの単位はクロック。最上段のピアノロールには C5、D5、E5、F5 の順に青い矩形が並ぶ。PChannel 10 は打楽器名の鍵盤で、ウィンドウ下端より下にも続く。

![3パートの入力。最上段の4音は幅と青い矩形の高さが異なる](figures/seg-note-batch-01-input.jpg)

## Edit Velocity の入口と入力欄

ピアノロールを右クリックして `Edit Velocity...` を選ぶか、Ctrl+L。未選択時は `Selected Notes` が淡色で、最初は `Part` にチェック。D5 の選択から開くと `Selected Notes` を選べる。対象欄の3択は Selected Notes、Part、All Parts in Sequence。

初期の方式は `Offset`。Start と End は符号付きの入力・上下スピンで、その右に `%` と `linear` がある。`Limit Range` に切り替えると Min・Max が有効になり、Offset 側の入力が淡色になる。未選択・Part のまま Min と Max を90にして Cancel すると、保存した6音の全フィールドは入力と一致した。次に開いたダイアログは Offset +0・+0、% の表示で、Min と Max は1・127だった。 [Cancel 後の SGP](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/velocity-cancel.sgp)

![未選択で Edit Velocity。Selected Notes は灰色、Part を選択](figures/seg-note-batch-02-velocity-none.jpg)

![Limit Range を選択すると Min・Max が有効](figures/seg-note-batch-03-velocity-range-enabled.jpg)

![90〜90を入力。ここでは Cancel で閉じる](figures/seg-note-batch-04-velocity-cancel-settings.jpg)

### 単一選択と3音のオフセット

単一選択では (383, 269) の D5 を赤くし、Selected Notes・linear で Start `+12`、End `+24` にして OK。D5 は80から92へ変わり、この1音には Start の差分が適用された。Ctrl+Z で80に戻した。

次に空セル (283, 219) から (522, 304) へ矩形選択すると C5・D5・E5 が赤、少し右の F5 と別パートは青。Ctrl+L で再表示したとき Start・End は +12・+24、方式は %。Start `-50`、End `+50` を入力して OK。C5 は40から20、D5 は80から77、E5 は110から127になった。中間の77は、選んだ最初と最後の開始時刻の間で割合を直線的に変えた場合の約77.1と整合する。この3音以外は元の値で、Ctrl+Z で3音とも復元した。 [単一選択の保存](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/velocity-single-linear.sgp) · [3音の保存](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/velocity-selected-percent.sgp) · [3音の Undo 後](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/velocity-percent-undo.sgp)

![D5 の単一選択から開くと Selected Notes](figures/seg-note-batch-05-velocity-single.jpg)

![Linear、Start +12、End +24](figures/seg-note-batch-06-velocity-linear.jpg)

![OK 後。D5 が赤いまま縦に少し高くなる](figures/seg-note-batch-07-velocity-single-result.jpg)

![単一の Velocity 変更を Ctrl+Z](figures/seg-note-batch-08-velocity-single-undo.jpg)

![矩形で最上段の C5・D5・E5 を赤く選び、F5 は青](figures/seg-note-batch-09-velocity-select-three.jpg)

![再表示した数値は +12・+24、方式は %](figures/seg-note-batch-10-velocity-remember-offset.jpg)

![Selected Notes に -50% から +50%](figures/seg-note-batch-11-velocity-percent.jpg)

![先頭3音の縦の塗りがそれぞれ変わる](figures/seg-note-batch-12-velocity-percent-result.jpg)

![3音のオフセット変更を Ctrl+Z](figures/seg-note-batch-13-velocity-percent-undo.jpg)

### Part と All Parts in Sequence の Limit Range

第1パートの空セルで右クリックから入り、`Part` と `Limit Range` で60〜100。低い C5 を60に、高い E5・F5 を100に収め、80の D5 は範囲内の値を保った。Ctrl+Z で入力に戻した。

今度は D5 だけが赤い状態から `All Parts in Sequence` を選び、Limit Range を85〜85に設定。3パート6音が85になった。Ctrl+Z 1回で6音を復元し、Ctrl+Y 1回で全音85に戻った。第2パートの A4 を F11 で確認すると Velocity 85。横位置や長さの差は保存データで個別に照合した。 [Part の保存](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/velocity-part-range.sgp) · [All Parts の保存](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/velocity-all-equal.sgp) · [Undo 後](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/velocity-all-undo.sgp) · [Redo 後](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/velocity-all-redo.sgp)

| 結果 | P1 C5 | P1 D5 | P1 E5 | P1 F5 | P2 A4 | P10 C5 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 入力・各 Undo 後 | 40 | 80 | 110 | 126 | 73 | 30 |
| Selected Notes、D5、linear | 40 | 92 | 110 | 126 | 73 | 30 |
| Selected Notes、最初の3音、% | 20 | 77 | 127 | 126 | 73 | 30 |
| Part、60〜100 | 60 | 80 | 100 | 100 | 73 | 30 |
| All Parts、85〜85 | 85 | 85 | 85 | 85 | 85 | 85 |

ノートの Velocity は矩形の縦の塗りに現れる。同じ倍率で未選択の青い矩形を画素比較した。P1 の C5、D5、E5、F5 と P2 の A4 の青い部分は入力時に3、7、10、11、6 px、全音85の保存を開き直すとすべて7 px。各音高行の下端側が残り、上端側の塗りが変化した。 [画素の読み取り手順](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/measure-note-heights.ps1) · [測定座標と高さ](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/note-heights.json)

![ピアノロールの右クリック。Quantize と Edit Velocity](figures/seg-note-batch-14-velocity-context.jpg)

![右クリックから開いたダイアログ。対象は Part](figures/seg-note-batch-15-velocity-part.jpg)

![Part の Limit Range を60〜100](figures/seg-note-batch-16-velocity-part-limits.jpg)

![OK 後は第1パートの低い音が太く、高い音が細く表示](figures/seg-note-batch-17-velocity-part-result.jpg)

![1音だけ赤い状態から All Parts in Sequence を選び85〜85](figures/seg-note-batch-18-velocity-all-limits.jpg)

![全パートを85にした直後。第2パートの音も高く描画される](figures/seg-note-batch-19-velocity-all-result.jpg)

![Ctrl+Z で異なる高さの矩形に戻る](figures/seg-note-batch-20-velocity-all-undo.jpg)

![Ctrl+Y で再び各音の高さがそろう](figures/seg-note-batch-21-velocity-all-redo.jpg)

![第2パート A4 の Velocity は85](figures/seg-note-batch-22-velocity-part2-result.jpg)

## Quantize の入口、分割の一覧と Strength

ピアノロールの右クリックメニューに `Quantize...`（Ctrl+Q）。未選択の初回は Part が選択され、Selected Notes は淡色。 `Change` の `Start Time(s)` と `Duration(s)` は別のチェック欄で、同時にチェックできる。この起動時の最初の表示では両方とも未チェック、Strength は100だった。

`Divide Beat into` の一覧は通常の音価を音符グリフ、その他の分割を数字つきのグリフで示す。開いて Home で先頭へ移し、2行目の音符で2分割、4行目の音符で4分割を選んだ。2分割は384クロック、4分割は192クロック。2分割、Start Time(s)、Strength 33を設定して Cancel するとノートは入力のまま。次に D5 を選んで開くと Selected Notes、Change の2欄は未チェック、Strength 100が出た。 [Cancel 後の SGP](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-cancel.sgp)

![未選択で Quantize。Part、Change 2項目とも未チェック、Strength 100](figures/seg-note-batch-23-quantize-none.jpg)

![Divide Beat into の一覧。音符グリフと数字を表示](figures/seg-note-batch-24-quantize-division-current.jpg)

![Home で一覧の先頭。2行目が2分割のグリフ](figures/seg-note-batch-25-quantize-division-top.jpg)

![2分割、Start Time(s)、Strength 33 の状態から Cancel](figures/seg-note-batch-26-quantize-cancel-settings.jpg)

![D5を選んで再表示。Selected Notes、Strength 100に戻る](figures/seg-note-batch-27-quantize-single.jpg)

### Strength 101、33、0

D5 だけを選択し、2分割・Start Time(s) にして `101` を入力したまま OK。ダイアログが閉じ、D5 の実開始は1,997から1,920へ。もう一度開くと Strength は100、Start Time(s) はチェックが残った。この入力では警告ダイアログを経ずに100相当で補正された。後で Undo して開くと Change のチェックは外れていた。

同じ D5 を入力状態から Strength 33 で補正すると、1,920を目標に1,997から1,972へ25クロック動いた。SGP の内訳は論理1,920を保ち、オフセットが77から52。長さ575と他の5音は入力と一致した。別の試行で All Parts、Start Time(s) と Duration(s)、4分割を選び、Strength 0で確定した保存は6音とも入力と一致した。再表示では Strength 0と Change の両チェックが残った。 [101 確定後](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-strength-101.sgp) · [33 確定後](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-single-start-33.sgp) · [0 確定後](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-zero.sgp)

![Strength 欄に101を入力した状態](figures/seg-note-batch-28-quantize-101.jpg)

![101で OK。ダイアログが閉じ、D5 の開始が左へ動く](figures/seg-note-batch-29-quantize-101-result.jpg)

![再表示時の Strength は100](figures/seg-note-batch-30-quantize-101-normalized.jpg)

![単一の D5、2分割、Start Time(s)、Strength 33](figures/seg-note-batch-31-quantize-single-33.jpg)

![部分補正の結果。D5 だけ選択状態で左へ動く](figures/seg-note-batch-32-quantize-single-33-result.jpg)

### Selected Notes の開始、Part の長さ

Velocity の矩形と同じ座標で3音を選び、`Selected Notes`、2分割、Start Time(s) のみ、100。C5 と D5 の開始は前の分割線へ、E5 は後ろの分割線へ移った。F5 と他パートの時刻・長さは入力と一致。Ctrl+Z で元の配置に戻した。

続いて D5 を選んで開くが、対象を Part に変え、2分割、Duration(s) のみ、100。選択した D5 に加え、第1パートの C5・E5・F5 の幅も変わった。第1パートの開始位置と、他パートの全ノートは入力と一致した。 [選択した3音の開始補正](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-selected-three.sgp) · [Part の長さ補正](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-part-duration.sgp)

| P1 の音 | 元の開始 → Selected Notes | 元の長さ → Part |
| --- | --- | --- |
| C5 | 480 → 384 | 300 → 384 |
| D5 | 1,997 → 1,920 | 575 → 384 |
| E5 | 3,751 → 3,840 | 1,000 → 1,152 |
| F5 | 6,971 → 6,971 | 600 → 768 |

![C5・D5・E5 の矩形選択](figures/seg-note-batch-33-quantize-three-selection.jpg)

![Selected Notes、開始のみ、2分割、Strength 100](figures/seg-note-batch-34-quantize-three-start.jpg)

![3音の開始位置が前後のグリッドへ移る](figures/seg-note-batch-35-quantize-three-result.jpg)

![Part、Duration(s) のみ、2分割](figures/seg-note-batch-36-quantize-part-duration.jpg)

![開始位置を保ったまま第1パート4音の幅が変わる](figures/seg-note-batch-37-quantize-part-result.jpg)

### All Parts で開始と長さを補正

3音を赤く選択した状態から `All Parts in Sequence` を選び、4分割と Change の両チェックを設定した。Strength 0 の対照のあと、同じダイアログを開き直し Strength を100にして OK。選択範囲外の F5、第2・第3パートでも保存値が変わった。第1パートの C5 の開始480は、384と576の中間で、この条件では後ろの576へ移った。すべてのオフセットは0、Velocity は入力どおり。Ctrl+Z と Ctrl+Y でそれぞれ6音の元の配置と補正後の配置が戻った。

| PChannel・音 | 開始（クロック） | 長さ（クロック） |
| --- | ---: | ---: |
| 1・C5 | 576 | 384 |
| 1・D5 | 1,920 | 576 |
| 1・E5 | 3,840 | 960 |
| 1・F5 | 6,912 | 576 |
| 2・A4 | 1,344 | 576 |
| 10・C5 | 5,760 | 192 |

第1パートを右端ボタンで折りたたむと、PChannel 2 と10を同時に表示できる。PChannel 10 の小さい C5 を選び F11。Start は `2・4・3・0`、Duration は `0・0・1・0`。Project を閉じた際に表示変更の保存確認が出た。最後の補正値は採取済みなので `No All` で閉じた。 [全パートの保存](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-all-start-duration.sgp) · [Undo 後](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-all-undo.sgp) · [Redo 後](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/saved/quantize-all-redo.sgp)

![All Parts、Start と Duration、4分割、Strength 0](figures/seg-note-batch-38-quantize-zero.jpg)

![Strength 0 の確定後に再表示。範囲と Change のチェックが残る](figures/seg-note-batch-39-quantize-zero-remembered.jpg)

![4分割で開始と長さを全パートに適用](figures/seg-note-batch-40-quantize-all-settings.jpg)

![第1と第2パートのノートが新しい開始位置と幅へ](figures/seg-note-batch-41-quantize-all-result.jpg)

![Ctrl+Z で全パートの補正を一度に戻す](figures/seg-note-batch-42-quantize-all-undo.jpg)

![Ctrl+Y で全パートの補正を再適用](figures/seg-note-batch-43-quantize-all-redo.jpg)

![第1パートを畳み、第2と第3パートのノートを表示](figures/seg-note-batch-44-quantize-show-third.jpg)

![PChannel 10 の C5。開始2・4・3・0、長さ1グリッド](figures/seg-note-batch-45-quantize-third-properties.jpg)

![パート表示を変えて Project を閉じたときの保存確認](figures/seg-note-batch-46-save-layout-prompt.jpg)

## 別プロセスでの再読込

Producer を通常終了し、プロセスが0になったことを確認して起動。Redo 後の2つの保存を別コピーから順に読んだ。両方で第2パートの A4 を選び F11。Velocity のコピーは85。Quantize のコピーは Start `1・2・4・0`、Duration `0・0・3・0`、Velocity 73。両 SGP の SHA-256 は開く前の保存と一致した。 [Velocity 再読込用](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/session/cold-velocity/Project2/Segment1.sgp) · [Quantize 再読込用](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/session/cold-quantize/Project2/Segment1.sgp)

同じ選択から再度コマンドを開くと、Edit Velocity は All Parts、Start −50・End +50、Min 85・Max 85を表示し、方式は Offset・%。Quantize は All Parts、4分割・Strength 100、Change の2欄は未チェックだった。どちらも設定を見て Cancel した。

![Producer を通常終了して別プロセスで起動](figures/seg-note-batch-47-restarted.jpg)

![全6音の Velocity 85 の保存物。最上段の青い矩形は同じ高さ](figures/seg-note-batch-48-reopened-velocity.jpg)

![再読込した第2パート A4 の Velocity 85](figures/seg-note-batch-49-reopened-velocity-p2.jpg)

![Edit Velocity 再表示。対象と入力値が残り、Offset と % が選択される](figures/seg-note-batch-50-reopened-velocity-settings.jpg)

![開始と長さを補正した別コピーを再読込](figures/seg-note-batch-51-reopened-quantize.jpg)

![再読込した A4。開始1・2・4・0、長さ3グリッド](figures/seg-note-batch-52-reopened-quantize-p2.jpg)

![Quantize 再表示。All Parts、4分割、100。Change は未チェック](figures/seg-note-batch-53-reopened-quantize-settings.jpg)

Project を閉じ、View のチェック4項目を確認した。応答する Producer は1プロセス。異なる拍子の区間をまたぐ Quantize、音の出力差、長時間の押下中カーソルはそれぞれ継続調査の対象。 [実行記録](../../../work/original-gui/SEG-07-note-batch-edits/20261115T065511414Z/run.json) · [調査計画](README.md)

![調査用の View の4項目](figures/seg-note-batch-54-final-view.jpg)

![Project を閉じた最後の画面](figures/seg-note-batch-55-final-idle.jpg)
