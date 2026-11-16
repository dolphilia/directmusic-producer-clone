# SEG-03・09　4/4から6/8へ変わる境界のルーラーと拍子ラベル

[調査計画](README.md) · [横スクロールとズーム](seg-03-horizontal-viewport.md) · [Tempo と Time Sig の初回検証](seg-09-tempo-timesig.md) · [実行記録](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/run.json) · [画像対応表](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/published-figures.json) · [保存値と画像座標の照合](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。Project Tree、Standard Toolbar、Transport Controls、Status Bar を表示し、Segment 子ウィンドウは最大化。黒い矢印と青い光は操作ツールの表示。x、y は各画像の左上を原点とする。

既存の `tempo-meter.sgp` を専用 Project2 の `Segment1.sgp` として使った。Length は20小節、48,384クロック。元ファイルと固定した入力は同じ SHA-256。Group 1 の TimeSig は先頭で4/4、1拍4グリッド、第4小節の9,216クロックから6/8、1拍3グリッド。Tempo は0クロックの120、4,608の96.50、4,908の120 BPM。Sequence 3本、展開したピアノロール、Pitch Bend と Expression の CC、Bands の既存表示も観測できる。 [固定した入力](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/inputs/Project2/Segment1.sgp)

## 拍子の境界と2段のルーラー

初期表示のルーラーは下段の小節番号だけ。TimeSig 左上の時計を押すと、上段に `00`、`01` のような秒表示が出る。初期の横倍率は0.048828125 px/クロック。4/4の4分音符1拍は768クロック、6/8の8分音符1拍は384クロック。小節・拍・グリッドは両ルーラーの下のトラック時間領域にもそろう。ピアノロールと2本の CC レーンで、太い小節線、青い拍線、細いグリッドの間隔が第4小節から変わる。

| 拍子 | 1小節 | 1拍 | 1グリッド |
| --- | ---: | ---: | ---: |
| 4/4・4分割 | 3,072クロック／150 px | 768クロック／37.5 px | 192クロック／9.375 px |
| 6/8・3分割 | 2,304クロック／112.5 px | 384クロック／18.75 px | 128クロック／6.25 px |

画像で確認できる青い拍線は、1小節目が x=312、349、387、第4小節が x=743、762、780、799、818。第4小節は x=723〜724 の黒線から始まる。96.50 BPM の区間が300クロックあるため、保存したテンポを積算した変更時刻は約6.04756秒。上段の `06` は第4小節の境界より少し左に描かれた。

| 左クリックした TimeSig 行の位置 | 濃色になった範囲 | Status Bar の Offset |
| --- | --- | --- |
| x=722, y=170 | 第3小節。6/8の実イベントは明るい行上にある | `00:00:06.020` |
| x=724, y=170 | 第4小節。6/8が選択範囲内に入る | `00:00:06.047` |
| x=726, y=170 | 第4小節 | `00:00:06.074` |

3番目の状態で右下の + を1回押すと、4/4側は187.5 px/小節、6/8側は140.625 px/小節に相当する表示へ変わった。赤い位置線は x=726、Offset は6.074秒。 − で元の倍率へ戻しても同じ位置線だった。画像の下部に出る赤い線と小節線の画素を照合した。 [座標の読み取り手順](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/measure-ruler.ps1) · [画像座標の記録](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/ruler-pixels.json)

![Segment1 の初期表示。実イベントは第1小節の4/4と第4小節の6/8](figures/seg-meter-viewport-01-start.jpg)

![時計をオンにした先頭。上段の秒と下段の小節番号が並ぶ](figures/seg-meter-viewport-02-two-rulers.jpg)

![x=722 の TimeSig。第3小節が濃色、Offset は 6.020 秒](figures/seg-meter-viewport-03-wide-before.jpg)

![x=724 で第4小節が選択され、Offset は 6.047 秒](figures/seg-meter-viewport-04-wide-exact.jpg)

![x=726。6/8の領域で Offset は 6.074 秒](figures/seg-meter-viewport-05-wide-after.jpg)

![拡大後も赤い位置線は x=726。小節と拍の間隔が広がる](figures/seg-meter-viewport-06-wide-zoom-in.jpg)

![縮小後も位置線は x=726。元の小節幅に戻る](figures/seg-meter-viewport-07-wide-zoom-back.jpg)

## 変更イベントを左へ隠したときの薄い文字

上の境界試験の後、横スクロールバーのつまみを動かした。第4小節の開始線がまだ時間領域の左端より右にある間は、そこに6/8の実イベントが見える。さらに数 px 動かして開始線を画面外に出すと、6/8の文字の右側が残る段階で、第5小節の開始線に薄い `4/4` が現れた。第4小節が完全に隠れた表示でも薄い `4/4` を確認した。以降の太い小節線の間隔は112.5 px相当、青い拍線は18.75 px相当。Sequence と CC も引き続き6/8の格子だった。

| 本体のサイズ | 先頭 | 境界をまたぐ表示 | 右終端の完全な番号 |
| --- | --- | --- | --- |
| 1280 × 752 px | 1から。第4小節も同時に見える | 6/8の実イベントが消える際、最初に開始線が収まる第5小節へ薄い文字 | 13〜20 |
| 946 × 536 px | 1から。第4小節も同時に見える | 右矢印で第4小節の開始線を左へ出すと、第5小節へ薄い文字 | 16〜20 |
| 531 × 536 px | 1・2。第4小節までにはスクロールが必要 | 6/8を左端近くへ表示してから右矢印で隠すと、第5小節へ薄い文字 | 19〜20 |

右端で矢印をさらに押しても小節線は同じ位置だった。本体を通常幅から狭幅にした段階では左の時間位置は残り、右側だけが切り詰められる。狭幅で第4小節の境界は x≒289。x=286 では第3小節の末尾、x=293 では第4小節の TimeSig 行が濃く選択された。 + と − の後も赤線は x=293。

幅を狭めるとき、通常幅の (936, 527) からのドラッグではサイズが変わらなかった。より右下の (941, 531) から (526, 531) に引くと幅531 px。戻すときはシステムメニューのサイズ変更でいったん1081 pxにし、グリップで946 pxに調整した。その後、最大化表示に戻した。

![第4小節の開始線が左に近い。濃色の選択内に6/8の実イベントがある](figures/seg-meter-viewport-08-event-visible.jpg)

![6/8の開始線が左端の約数ピクセル右にある](figures/seg-meter-viewport-09-event-near-clip.jpg)

![第4小節の開始線が左端の外。6/8の文字の一部と第5小節の薄い4/4が両方見える](figures/seg-meter-viewport-10-event-text-clipped.jpg)

![開始線も6/8の文字も画面外。第5小節に薄い4/4](figures/seg-meter-viewport-11-event-hidden.jpg)

![最大化で右端。第13〜20小節は6/8の格子、最初の完全な小節に薄い4/4](figures/seg-meter-viewport-12-wide-right.jpg)

![通常幅946 pxで先頭を表示。第4小節まで両方の拍子が見える](figures/seg-meter-viewport-13-normal-start.jpg)

![通常幅で左寄りになった第4小節の6/8](figures/seg-meter-viewport-14-normal-boundary.jpg)

![通常幅でも第4小節を越すと第5小節に薄い4/4](figures/seg-meter-viewport-15-normal-past.jpg)

![通常幅の右端。完全な番号は16〜20](figures/seg-meter-viewport-16-normal-end.jpg)

![幅531 pxの先頭。見える番号は1・2。第4小節は横スクロールで表示する](figures/seg-meter-viewport-17-narrow-start.jpg)

![幅531 pxで6/8のイベントを左端付近に表示](figures/seg-meter-viewport-18-narrow-boundary.jpg)

![x=286で境界直前をクリックし、第3小節の末尾を選択](figures/seg-meter-viewport-19-narrow-before.jpg)

![x=293で第4小節を選択。6/8の行が濃色](figures/seg-meter-viewport-20-narrow-after.jpg)

![狭幅でも拡大後の赤い位置線は x=293](figures/seg-meter-viewport-21-narrow-zoom.jpg)

![縮小しても位置線は x=293。第5小節の線の位置が戻る](figures/seg-meter-viewport-22-narrow-zoom-back.jpg)

![狭幅で6/8イベントを左へ出すと、第5小節に薄い4/4](figures/seg-meter-viewport-23-narrow-past.jpg)

![狭幅で右端。第19小節に薄い4/4、第20小節が右端に収まる](figures/seg-meter-viewport-24-narrow-end.jpg)

## 第19小節の薄い文字で F11、Insert、Undo

1. 幅531 pxの右端、薄い `4/4` が出ている第19小節の TimeSig 行をクリック。時刻線と選択範囲が付いた。F11 の `Time Signature Properties` では `Time Signature` が空で、Measure 欄は操作不可。
2. パネルを閉じて Insert。第19小節に実イベント `4/4` が追加され、Properties に Measure 19 が出る。第19小節から時間領域の拍間隔が広がる。保存すると43,776クロックの `4/4・4分割` が追加され、全長は49,920クロックに変わった。
3. Ctrl+Z、Ctrl+S。タイムラインの小節線、`tims` の2イベントと全長48,384クロックが元に戻った。元ファイルと比較すると表示用の `sgdl` 以外のチャンクも一致した。直後の第19小節には薄い `6/8`。同じプロセスで子だけを閉じて開き直した後と、通常終了して別プロセスでこの保存を開いた後も、右端側の薄い表示は6/8だった。 [Insert 後の保存](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/saved/041-insert-m19.sgp) · [Undo 後の保存](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/saved/045-undo-insert.sgp)

![第19小節の薄い表示をクリックすると、その小節が濃色になる](figures/seg-meter-viewport-25-pale-click.jpg)

![薄いラベルを選んでF11。Time Signature の欄は空](figures/seg-meter-viewport-26-pale-properties.jpg)

![Insert 後の Properties。第19小節、4/4、操作可能な入力欄](figures/seg-meter-viewport-27-insert-properties.jpg)

![追加された4/4は選択色で表示され、第19小節から格子の幅が広がる](figures/seg-meter-viewport-28-insert-viewport.jpg)

![Undo 後は格子が元に戻る。第19小節の薄い文字は6/8](figures/seg-meter-viewport-29-undo.jpg)

![同じプロセスで子を開き直した右端。薄い6/8](figures/seg-meter-viewport-30-same-process-undo.jpg)

![通常終了後、別プロセスでUndo保存を読み込んだ右端。薄い6/8](figures/seg-meter-viewport-31-cold-undo.jpg)

## 薄いラベルが変わる操作順

別プロセスで同じ初期ファイルのコピーを開き、Project を開き直す対照と、開いたまま操作を続ける対照を取った。比較時の右端は第13〜20小節。太い小節線と青い拍線が同じ座標でも、TimeSig の薄い文字が変わった。

| 操作順 | 右端の薄い TimeSig |
| --- | --- |
| 読み込んで、そのままつまみを右端へドラッグ | 6/8 |
| Project を開き直し、時計をオンにしてから右端へドラッグ | 6/8 |
| Project を開き直し、第4小節側の x=726 だけをクリックして右端へドラッグ | 6/8 |
| 直前の試行から先頭へ戻し、第3小節側の x=722 をクリックして右端へドラッグ | 4/4 |
| さらに先頭へ戻し、第4小節側の x=726 をもう一度クリックして右端へドラッグ | 4/4を保つ |
| 別試行で4/4が表示された右端の小節ルーラーをクリック | 4/4を保つ |

第3小節をクリックした後の4/4は、初期に観測した操作順を、時計を出さずズームも操作しない条件で再現した。表示が変わっても、保存した実イベントは先頭4/4と第4小節6/8。実装内部の保持・更新条件は画面と保存値から確認できる範囲に限る。

![元ファイルの別コピーを開き、選択を加えず右端へ移すと6/8](figures/seg-meter-viewport-32-direct-end.jpg)

![時計の表示切替だけを行った場合の右端も6/8](figures/seg-meter-viewport-33-clock-only.jpg)

![第4小節の6/8だけをクリックして右端へ移ると6/8](figures/seg-meter-viewport-34-after-only.jpg)

![同じ文書を先頭へ戻し、第3小節末尾 x=722 をクリック](figures/seg-meter-viewport-35-before-only-click.jpg)

![第3小節末尾をクリックした後の右端。前の4/4が薄く残る](figures/seg-meter-viewport-36-before-only-end.jpg)

![その後に6/8をクリックし直して右端へ行っても薄い4/4が残る](figures/seg-meter-viewport-37-retained-after-six-eight.jpg)

![別の試行で右端の小節ルーラーをクリックしても薄い4/4は維持](figures/seg-meter-viewport-38-retained-after-ruler.jpg)

### 先頭を3/4に設定した対照

最初の試験セッションで、Undo 後に先頭へ戻し、第1小節の実イベントを選んだ。F11 → 音符ボタン → Change Time Signature で、Beats Per Measure を4から3へ変更。Beat は4、1拍のグリッド数は4を維持。第4小節の開始線は約112 px左へ動く。第4小節の6/8は同じ小節番号で保存されたが、開始は9,216から6,912クロックになり、全長も46,080クロックになった。Sequence 3本のトラック本体はバイト一致。Tempo は120、96.50、120 BPMの順を保ち、後者2イベントが4,141・4,142クロックになる。Bands のチャンクにも差があった。 [3/4対照の保存](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/saved/060-first-3-4-start.sgp) · [トラックごとの照合](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/audit.json)

この保存を別プロセスで開き、境界をクリックせず右へドラッグすると、境界直後と右端では薄い `6/8`。同じ3/4対照を開き直し、第4小節の直前 x=609、y=170 をクリックしてから右端へ移ると、薄い値は `3/4` になった。格子の後半は6/8。先頭が4/4のときと同じ操作で、変更前の拍子の値に応じて薄いラベルが切り替わることを確認した。

![先頭イベントのダイアログ。Beats Per Measure を3にする](figures/seg-meter-viewport-39-change-first-dialog.jpg)

![先頭が3/4。6/8イベントは第4小節に残る](figures/seg-meter-viewport-40-first-three-start.jpg)

![先頭を編集・保存した直後に右端へ移動した時点では薄い6/8](figures/seg-meter-viewport-41-first-three-live-end.jpg)

![3/4の保存を別プロセスで開いた先頭。時刻と小節を表示](figures/seg-meter-viewport-42-first-three-reopened.jpg)

![境界直後を横スクロールで表示した対照。最初の完全な小節に薄い6/8](figures/seg-meter-viewport-43-first-three-past.jpg)

![変更前をクリックせず右端へ移動した3/4対照。薄い6/8](figures/seg-meter-viewport-44-first-three-end.jpg)

![3/4対照で第4小節の直前 x=609 をクリック](figures/seg-meter-viewport-45-first-three-before.jpg)

![そのまま右端へスクロールすると薄い3/4。格子は6/8のまま](figures/seg-meter-viewport-46-first-three-pale.jpg)

すべて試験用のコピーで観測し、再読込に使った3本の .sgp は入力として固定したファイルと照合した。終了時は Project を閉じ、調査用の4項目を表示したまま、応答中の Producer が1プロセスであることを確認した。複数グループで TimeSig が重なる場合の優先順位と、ポインターの押下中の形状は追試対象。 [最終プロセス](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/final-process.json)

撮影補助ログの保存先を切り替えた際、前回調査の開始時 UI Automation ログ1件を上書きした。今回の補助ログは今回のフォルダーへ移した。前回の開始画像と画像メタデータは残っている。 [補助ログの訂正記録](../../../work/original-gui/SEG-03-09-meter-viewport/20261115T051729266Z/capture-log-correction.json)

![終了時の View。検証に必要な4項目のみチェック](figures/seg-meter-viewport-47-restored-view.jpg)
