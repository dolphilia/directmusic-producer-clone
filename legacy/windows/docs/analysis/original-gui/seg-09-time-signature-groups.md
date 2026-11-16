# SEG-09　複数グループの TimeSig と Sequence の格子

[調査計画](README.md) · [Tempo と Time Sig の初回検証](seg-09-tempo-timesig.md) · [拍子が変わる境界と薄いラベル](seg-03-09-meter-viewport.md) · [Segment Properties](seg-10-properties.md) · [実行記録](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/run.json) · [画像対応表](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/published-figures.json) · [保存値と座標の照合](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親と Segment 子ウィンドウは最大化し、Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示した。画像は全景1280×752 px、主な Properties は391×200 px。x と y は各画像の左上が原点。黒い矢印と青い光は操作ツールの表示で、この調査で記録するカーソルの位置を示す。

## 入力と初期表示

前回の Project2 を専用コピーにし、固定入力の Segment1.sgp に下表の4トラックを入れた。Group 1 の TimeSig と、両 Sequence の元のノート・CC を使用。先頭の TimeSig を複製して Group 2 へ割り当て、拍子とグリッドを変更した。Group 1 と Group 2 の順で表示し、各グループ内では TimeSig が Sequence の上に並ぶ。2本の Sequence の表示名を Keys One、Keys Two とした。Tempo、Bands、3本目の Sequence はこの素材から外した。固定入力の長さは48,384クロック、横倍率は0.048828125 px/クロック。 [入力と出自](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/fixture.json) · [固定した Segment](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/inputs/Project2/Segment1.sgp) · [入力生成手順](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/prepare.py)

| 行 | 先頭 | 9,216クロックから |
| --- | --- | --- |
| Group 1 TimeSig | 4/4、1拍4グリッド | 6/8、1拍3グリッド |
| Group 2 TimeSig | 3/4、1拍3グリッド | 5/8、1拍2グリッド |

Keys One は Group 1、PChannel 1 で、元のノートと Pitch Bend、Expression を持つ。Keys Two は Group 2、PChannel 2 で、C5 のノートを持つ。CC はない。

黒い小節線は Group 1 と Group 2 で別々に並ぶ。青い拍線は先頭から9,216クロックまで同じ間隔。4/4の3小節と3/4の4小節が同じクロック数なので、境界は両方 x=723〜724。共通ルーラー左上の時計をクリックすると秒番号の段が現れ、この位置の秒表示は `06`。

![専用 Project。Group 1 と Group 2 に TimeSig と折りたたんだ Sequence がある](figures/seg-meter-groups-01-fixture.jpg)

![時計をオン。上段に秒、下段に Group 1 の小節番号](figures/seg-meter-groups-02-two-rulers.jpg)

## 同じ x での選択と小節番号

TimeSig 行で変更直後の x=729 を左クリックすると、対象行が淡い黄色、イベントが属する1小節が濃紺になり、赤い縦の現在位置線が全行を横切る。Group 1 の行（y=148）では第4小節、Group 2 の行（y=191）では第5小節が濃色になる。それぞれの次の小節線までが濃色区間なので、Group 2 の区間が短い。Status Bar の Offset はどちらも `00:00:06.066`。F11 を押すと浮動の Time Signature Properties が開く。開いたまま別の TimeSig 行をクリックすると、同じ窓の値が更新される。

| 操作対象 | Time Signature | グリッド | Measure | 共通ルーラーの境界 |
| --- | --- | ---: | ---: | ---: |
| Group 1、x=729 | 6/8 | 3 | 4 | 4 |
| Group 2、x=729 | 5/8 | 2 | 5 | 4 |

![Group 1 の境界直後。第4小節が濃色、赤線は x=729](figures/seg-meter-groups-03-group1-new-selected.jpg)

![Group 1 の Time Signature Properties。6/8、3グリッド、Measure 4](figures/seg-meter-groups-04-group1-meter-properties.jpg)

![同じ x の Group 2。行の濃色区間が短くなり、上の番号は4](figures/seg-meter-groups-05-group2-new-selected.jpg)

![Group 2 の Time Signature Properties。5/8、2グリッド、Measure 5](figures/seg-meter-groups-06-group2-meter-properties.jpg)

## 右端に出る薄い拍子ラベル

両行でそれぞれ x=729 をクリックしてから、水平スクロールバーのつまみを右端までドラッグした。両方の実イベントが左へ出た状態で、Group 1 には薄い `6/8`、Group 2 には薄い `5/8` が描かれた。Group 1 の文字は x=359 付近、Group 2 は x=284 付近。表示位置は各行の格子に応じて異なる。

つまみを左端に戻し、今度は両行で変化の直前 x=720 を順にクリックした。Group 1 は第3小節、Group 2 は第4小節が濃色になり、どちらも Offset は `00:00:05.946`。同じ右端へ移動すると Group 1 は薄い `4/4`、Group 2 は薄い `3/4` になった。両行とも、クリックした位置を変えると同じ時間範囲に別の薄いラベルが出る。片方の行だけをクリックしたときの両ラベルの更新は追試に残す。4回の保存で両 TimeSig のレコードは固定入力と一致した。 [保存値の照合](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/audit.json)

![選択後に右端へ移動。Group 1 に薄い6/8、Group 2 に薄い5/8](figures/seg-meter-groups-07-right-new-labels.jpg)

![境界前の Group 1。広い第3小節が濃色](figures/seg-meter-groups-08-group1-prior-selected.jpg)

![同じ x の Group 2。短い第4小節が濃色](figures/seg-meter-groups-09-group2-prior-selected.jpg)

![同じ右端。Group 1 に薄い4/4、Group 2 に薄い3/4](figures/seg-meter-groups-10-right-prior-labels.jpg)

## 展開した Sequence と CC の格子

格子右端の小ボタンで先に Group 2、次に Group 1 を展開した。それぞれに縦の鍵盤、ピッチ行と時間格子が出る。Group 1 は鍵盤の下に PBend、11 Expression の曲線レーンが出て、Group 2 の鍵盤下端は画面下へはみ出す。PBend 右端の小ボタンを押すと、2本の CC レーンがまとめて高さ約22 px の `CC` 行に縮み、上段に `PB, Expr`、下段の鍵盤の直下には `No CC Tracks` が見える。縦に並ぶ二つのピアノロールは横スクロールを共有する。

| Sequence と位置 | 小節 | 拍 | グリッド |
| --- | ---: | ---: | ---: |
| Group 1、境界前 | 3,072クロック／150 px | 768／37.5 px | 192／9.375 px |
| Group 1、境界後 | 2,304クロック／112.5 px | 384／18.75 px | 128／6.25 px |
| Group 2、境界前 | 2,304クロック／112.5 px | 768／37.5 px | 256／12.5 px |
| Group 2、境界後 | 1,920クロック／93.75 px | 384／18.75 px | 192／9.375 px |

長さは保存した拍子と横倍率から計算した。全景 JPEG の太い黒線を測ると、右側に進む順に Group 1 は `423, 573, 723, 836, 948` px、Group 2 は `386, 498, 611, 723, 817, 911` px。座標は線の左端。共通ルーラーは Group 1 と画素単位で一致した。青い拍線と細い分割線は各 Sequence の小節配置に沿う。Group 1 の展開中の CC もその上のピアノロールの小節線とそろう。 [小節線の読み取り手順](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/measure-ruler.ps1) · [画像座標](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/ruler-pixels.json)

Group 2 の C5 をクリックすると、ノート矩形が青から赤に変わり、上段には青のノートが残る。Group 2 側の白鍵に対応するピッチ行が淡い黄色になり、Status Bar に `Note 00:02.250`、`Offset 00:00:02.320` が並ぶ。この操作でも共通ルーラーの小節線はそのまま。

![Group 2 だけを展開したピアノロール](figures/seg-meter-groups-11-group2-piano.jpg)

![両 Sequence を展開。Group 1 の PBend と Expression は独立行](figures/seg-meter-groups-12-piano-and-cc.jpg)

![CC を折りたたみ2つのピアノロールを表示。上段と下段で小節線が異なる](figures/seg-meter-groups-13-both-pianos.jpg)

![Group 2 の C5 を選択。ノートが赤、行の白鍵域が淡い黄色](figures/seg-meter-groups-14-group2-note.jpg)

## Segment Properties の参照グループ

Project Tree でファイルの子 `Segment1` を選び、F11 で Segment Properties を出す。Segment タブでは Start Time に Bar、Beat、Grid、Tick の4つの入力欄が並ぶ。その下に `Use TimeSig of Track Group` の数値欄と上下スピン、右側に `Extend Primary TimeSig` チェックボックスがある。上段右側の Length ボタンは小節数を表示する。保存後にエディターで F11 を押すと、最後に選んだノートの Sequence Properties が出る場合があった。Tree の論理 Segment を選び直すと Segment Properties が開いた。両 Sequence のノート・CC レコードは固定入力とバイト一致した。 [保存値の照合](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/audit.json)

1. Group 1 で Bar、Beat、Grid を順に `2`、Tick を `10` に入力し、各欄で Tab を押す。Length は `20 Bars`。Properties を閉じて Ctrl+S。
2. Tree から同じ Properties を開き直し、`Use TimeSig of Track Group` の上スピンを1回押す。表示上の Start at は `2・3・1・202`、Length は `25 Bars`。両 Sequence と共通ルーラーの小節線は同じ位置。再び Ctrl+S。
3. 同じ上スピンでもう1つ進める。Group 3 は TimeSig 行を持たない。この条件の Properties は4/4・1拍4グリッド相当となり、Length は `16 Bars`、Start at は `2・2・1・191`。この時点で Tick の表示が202から191に減っている。`Extend Primary TimeSig` をオンにしても、表示上の Start at、Length と格子は同じ。オンの状態を Ctrl+S で保存した。
4. チェックを外して下スピンで Group 2 に戻すと `2・3・1・191`。Bar は2のまま、Beat、Grid、Tick を `2・2・10` に入力し、各欄で Tab を押してから保存した。Loop タブは Repeat が0で、Music Time Looping の端点欄は淡色。

![Segment Properties の初期値。Group 1、20 Bars、Start at 1・1・1・0](figures/seg-meter-groups-15-group1-start-initial.jpg)

![Bar に2を入れて Tab](figures/seg-meter-groups-16-group1-bar.jpg)

![Beat に2を入れて Tab](figures/seg-meter-groups-17-group1-beat.jpg)

![Grid に2を入れて Tab](figures/seg-meter-groups-18-group1-grid.jpg)

![Tick に10を入れて Tab。Group 1 で2・2・2・10](figures/seg-meter-groups-19-group1-tick.jpg)

![保存後にそのまま F11。Sequence Properties が開いた](figures/seg-meter-groups-20-focused-note-properties.jpg)

![Tree で Segment1 を選び直した後の Segment Properties](figures/seg-meter-groups-21-group1-after-save.jpg)

![Group 2 に切り替えた全景。共通ルーラーと両 Sequence の小節線は同じ位置](figures/seg-meter-groups-22-group2-same-clock-full.jpg)

![Group 2。25 Bars、Start at 2・3・1・202](figures/seg-meter-groups-23-group2-same-clock.jpg)

![Group 3。16 Bars、Start at 2・2・1・191](figures/seg-meter-groups-24-group3-default.jpg)

![Extend Primary TimeSig をオン。開始位置と小節数の表示は同じ](figures/seg-meter-groups-25-group3-extend.jpg)

![Group 2 に戻す。Start at 2・3・1・191](figures/seg-meter-groups-26-group2-return.jpg)

![Group 2 の Beat を2に再入力](figures/seg-meter-groups-27-group2-beat.jpg)

![Group 2 の Grid を2に再入力](figures/seg-meter-groups-28-group2-grid.jpg)

![Group 2 の Tick を10に再入力。Group 2 で2・2・2・10](figures/seg-meter-groups-29-group2-tick.jpg)

![Group 2 保存後の Loop タブ。Repeat は0](figures/seg-meter-groups-30-loop-tab.jpg)

### SGP との照合

すべての保存で `segh` の Segment 長は48,384クロック。Group 1 で指定した開始時刻は 3,072 + 768 + 192 + 10 = 4,042 クロック。Group 2 へ切り替えた直後の表示は 2,304 + 2 × 768 + 202 = 4,042 に対応する。同じ `2・2・2・10` を Group 2 で入れ直すと 2,304 + 768 + 256 + 10 = 3,338。Group 3 の保存は 3,072 + 768 + 191 = 4,031 で、切替前より11クロック小さかった。いずれも画面に表示された開始位置と整合する。Group 3 で 191 を上限とする一般条件と `Extend Primary TimeSig` の再生時の作用は追試に残す。 [照合スクリプト](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/audit.py)

| 保存時点 | Length 表示 | Start at（Bar・Beat・Grid・Tick） | `segh` 開始クロック | `segd` 参照グループのビット |
| --- | ---: | --- | ---: | --- |
| [Group 1 の編集](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/saved/026-save-group1.sgp) | 20 | 2・2・2・10 | 4,042 | `0x1` |
| [Group 2 へ切替直後](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/saved/034-save-group2-same-clock.sgp) | 25 | 2・3・1・202 | 4,042 | `0x2` |
| [Group 3、Extend オン](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/saved/040-save-group3-extended.sgp) | 16 | 2・2・1・191 | 4,031 | `0x4` |
| [Group 2 で再入力](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/saved/049-save-group2-edited.sgp) | 25 | 2・2・2・10 | 3,338 | `0x2` |

Group 3 のオンの保存で Segment ヘッダー flags フィールドが `0x02000000`。他の3保存は `0x00000000`。両グループの拍子4件、2本の Sequence のノート・CC、横倍率は4保存を通じて固定入力と一致した。対照の観測でも音符の移動や再生は行っていない。 [照合結果](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/audit.json)

## Group 1 の TimeSig を除いた対照

固定入力から Group 1 の TimeSig だけを外した別コピーを開いた。Group 2 の TimeSig と両 Sequence は同じ。共通ルーラーは Group 2 の小節線 `386, 498, 611, 723, 817, 911` px とそろい、境界の小節番号が5になる。Group 1 の Sequence は黒線が `423, 573, 723, 873` px、境界前後とも150 px間隔で、4/4の分割を描く。Group 2 は境界の前後で小節線間隔が変わる。共通ルーラーと Group 1 の Sequence は別の参照条件を使っている。この比較の対象は Group 1 と Group 2 の2本と、Group 2 のみを置いた場合。 [比較用 Segment](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/without-group1/Project2/Segment1.sgp) · [画像座標](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/ruler-pixels.json)

対照では時計と Sequence・CC の表示を変更した。Project を閉じると Segment1.sgp の保存確認が出るので `No All` で閉じた。作業後の対照の SGP を読み取り、差が Group 1 の TimeSig の有無だけであることを照合した。 [照合結果](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/audit.json)

![Group 1 TimeSig を除いた対照。共通ルーラーの x=724 は第5小節](figures/seg-meter-groups-31-control-ruler.jpg)

![対照のピアノロールと CC。Group 1 の太い線は150 px間隔](figures/seg-meter-groups-32-control-cc.jpg)

![対照のピアノロールを比較。共通ルーラーと Group 2 がそろい、Group 1 は4/4](figures/seg-meter-groups-33-control-pianos.jpg)

![対照を閉じると SGP の保存確認。No All で閉じた](figures/seg-meter-groups-34-control-save-prompt.jpg)

## 別プロセスで開き直す

Project を閉じ、Producer を通常終了。Producer ウィンドウ・プロセスがともに0であることを確認してから、同じ調査用実行ファイルを起動した。別コピーの Project2 から最後の Group 2 の保存を開くと、展開した両 Sequence と縮めた CC、参照先 Group 2、`25 Bars`、`2・2・2・10` が復元された。共通ルーラーは Group 1 の格子とそろう。時計行は秒番号なし、赤い現在位置線は原点。再読込用 SGP は再読込後も最終保存と SHA-256 が一致する。 [実行記録](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/run.json) · [再読込用 SGP](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/reopen/Project2/Segment1.sgp)

![別プロセスで起動した直後の空の画面](figures/seg-meter-groups-35-restarted-idle.jpg)

![Group 2 設定の保存物を別プロセスで開いた Segment エディター](figures/seg-meter-groups-36-reopened-editor.jpg)

![再読込の全景。共通ルーラーは Group 1、Segment Properties の参照は Group 2](figures/seg-meter-groups-37-reopened-full.jpg)

![再読込の Properties。2・2・2・10、Group 2、25 Bars](figures/seg-meter-groups-38-reopened-properties.jpg)

Project を閉じ、View のチェック4項目を確認した。最後は空の Project Tree と灰色の作業領域を表示する1プロセスで応答中。次回は Tempo の入力境界と同じ Tick の複数イベントを専用コピーで試す。この資料の追試範囲は、複数ビットに割り当てた TimeSig 同士の重複、Group 3 の開始値制限の範囲、Extend 設定の再生時の作用、押下中のネイティブカーソル。 [実行記録](../../../work/original-gui/SEG-09-time-signature-groups/20261115T054113687Z/run.json) · [Tempo と Time Sig の初回検証](seg-09-tempo-timesig.md)

![終了時の View メニュー。表示は調査用4項目](figures/seg-meter-groups-39-final-view.jpg)

![調査 Project を閉じた待機画面](figures/seg-meter-groups-40-final-idle.jpg)
