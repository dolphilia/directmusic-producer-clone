# SEG-14　条件付き Enter と親・子のコード変更位置

[調査計画](README.md) · [子の Enter と Align](seg-14-trigger-variation-enter.md) · [親の Chord と Enable Control](seg-14-trigger-parent-chord.md) · [試験入力と保存値](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/fixture.json) · [全 MIDI イベント](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/measurements.json)

2026-11-15〜16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の作業用コピー。画面1166×352 px。スクリーンキーボードとの重なりを避けて採取した。青い光と黒い矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。採取中だけ Wave/MIDI Export Toolbar を表示し、Tempo Modifier は x100%。

## Trigger と Enter を固定

親 **BGDawn** は4小節、4/4、100 BPM、Repeat 0。1件の Segment Trigger を **4140 clocks** に置き、**Secondary、Quick Response、Controlling Segment オフ、Align to Barline / on any Beat** を固定した。前回の保存版と同じで、子のローカル0は親の **3072 clocks**。親自身の Ch. 1 は192・7680 Tickにキー44。

子 **SSBird** は2小節、4/4。Ch. 2 の Sequence で開始位置を、Ch. 13 の Pattern で初回の Variation を読む。Variation 1 はベロシティ61、2は86。Var Switch Point の2件はローカル **960 clocks（Grid 5、Variation 1）** と **2304 clocks（Grid 12、Variation 2）**。後者が親の **5376** に対応する。後者の **Trigger only with Chord Change** は条件付きでオン。無条件の対照 U00 は同じ点の flags だけを5から1へ変更した。

![親の Timeline が入る比較用の幅](figures/enter-pos-01-05-comparison-geometry-0.jpg)

![書き出しの間だけ MIDI のツールバーを表示](figures/enter-pos-02-07-export-view-1.jpg)

![親子を含む C00 の FarmGameProject を選択](figures/enter-pos-03-c00-farm-path-1.jpg)

![親 BGDawn の Tempo、Time Sig と Segment Trigger](figures/enter-pos-04-c00-parent-0.jpg)

![C00 の MIDI の出力先](figures/enter-pos-05-c00-midi-path-1.jpg)

## コードを前後1グリッドと次の拍に置く

前回原版で保存した **2C#M** のレコードを比較用 SGP にコピーし、コードの時刻欄を192 clocksずつ動かした。子の全64件の Pattern ノートレコードは共通。子自身のコードを移した条件でも、編集画面から保存してノート値を書き換える操作は挟んでいない。試験ごとに Project フォルダーを分け、同名の BGDawn と SSBird をそのフォルダー内だけで参照させた。 [素材の作成](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/prepare_enter_positions.py)

- **C00〜C03** は親に Chord Track がない。子には共通の先頭 1CM7 があり、2C#M を付けない対照と、Enter の前・同時・後を比較。
- **P00〜P07** は親の Chord Track を残し、Enable Control と Send Notifications をオン。子は先頭 1CM7 のみ。P00 は親にコードイベントがない。P01〜P03 は Enter 付近の 2C#M が親の最初の1件。P04 は親の先頭に 1CM7 だけを置いた対照。P05 は最初の 2C#M を次の拍の6144 clocksに置く。P06・P07 は先頭に 1CM7 を残し、2C#M をそれぞれ5568・6144 clocksに置く。
- **U00** は親に Chord Track がなく、子の Enter は無条件。子は先頭 1CM7 のみ。

| 位置 | 子のローカル clocks | 同じ位置を親で表した clocks |
| --- | ---: | ---: |
| Enter の1グリッド前 | 2112 | 5184 |
| Enter と同じ | 2304 | 5376 |
| Enter の1グリッド後 | 2496 | 5568 |
| Enter の次の拍（親側の対照） | 3072 | 6144 |

![P00。親の Chord Track にイベントなし](figures/enter-pos-06-p00-parent-0.jpg)

![P01。親の最初のコードが1グリッド前](figures/enter-pos-07-p01-parent-0.jpg)

![P02。親の最初のコードが Enter と同時](figures/enter-pos-08-p02-parent-0.jpg)

![P03。親の最初のコードが1グリッド後](figures/enter-pos-09-p03-parent-0.jpg)

![P04。親の先頭に 1CM7](figures/enter-pos-10-p04-parent-0.jpg)

![P05。親の最初のコードが次の拍](figures/enter-pos-11-p05-parent-0.jpg)

![P06。親に先頭 1CM7 と1グリッド後の 2C#M](figures/enter-pos-12-p06-parent-0.jpg)

![P07。親に先頭 1CM7 と次の拍の 2C#M](figures/enter-pos-13-p07-parent-0.jpg)

## 親を先頭から再生した結果

各 Project の **BGDawn** を前面にし、Transport の同名の対象を確認して、書き出しを待機。**Play From Start** を押して自然終了後に採取した。MIDI は768 ticks／四分音符、100 BPM。表の「キーの区間」は Pattern の Note On の開始 Tick とキー。開始位置は子の Sequence と Pattern で独立に読んだ。

| 条件 | コード時刻（親／子） | 子 Sequence | 子 Pattern | 初回 Variation | Pattern のキーの区間（開始 Tick） |
| --- | --- | --- | --- | --- | --- |
| [C00](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/C00.mid) 子に追加のコードなし | [親 Track なし](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C00/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C00/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 1 | 5376から96 |
| [C01](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/C01.mid) 子の Enter より1グリッド前 | [親 Track なし](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C01/FarmGameProject/BGDawn.sgp)／[子 0・2112](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C01/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 1 | 5376から96 |
| [C02](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/C02.mid) 子の Enter と同時 | [親 Track なし](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C02/FarmGameProject/BGDawn.sgp)／[子 0・2304](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C02/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 1 | 5376から96 |
| [C03](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/C03.mid) 子の Enter より1グリッド後 | [親 Track なし](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C03/FarmGameProject/BGDawn.sgp)／[子 0・2496](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C03/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 1 | 5376から96 |
| [P00](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/P00.mid) 親の Chord Track にイベントなし | [親 空](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P00/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P00/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 1 | 5376から96 |
| [P01](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/P01.mid) 親の最初のコードが1グリッド前 | [親 5184](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P01/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P01/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 2 | 5376から85 |
| [P02](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/P02.mid) 親の最初のコードが Enter と同時 | [親 5376](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P02/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P02/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 2 | 5376から85 |
| [P03](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/P03.mid) 親の最初のコードが1グリッド後 | [親 5568](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P03/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P03/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 2 | 5376から85 |
| [P04](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/P04.mid) 親の先頭に 1CM7 | [親 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P04/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P04/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 2 | 5376から72 |
| [P05](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/P05.mid) 親の最初のコードが次の拍 | [親 6144](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P05/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P05/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 2 | 5376から85 |
| [P06](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/P06.mid) 親に先頭 1CM7 と1グリッド後の 2C#M | [親 0・5568](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P06/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P06/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 2 | 5376から85 |
| [P07](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/P07.mid) 親に先頭 1CM7 と次の拍の 2C#M | [親 0・6144](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P07/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/P07/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 2 | 5376から72、6144から85 |
| [U00](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/U00.mid) 子の Enter が無条件 | [親 Track なし](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/U00/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/U00/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 2 | 5376から84 |
| [C00-replay](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/midi/C00-replay.mid) 親の比較と無条件の対照を終えた後の C00 再読込 | [親 Track なし](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C00/FarmGameProject/BGDawn.sgp)／[子 0](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/inputs/C00/FarmGameProject/SSBird.sgp) | 5376 | 5376 | 1 | 5376から96 |

全13条件と最後の C00 再読込で、子の Sequence と Pattern は **5376 Tick** から始まった。各回で子の Sequence は21音、Pattern は20音。親自身の2音の時刻・キーも一致した。

- **C00〜C03、P00、C00-replay** の MIDI は全バイト一致。子だけに 2C#M を置いた前・同時・後の3条件でも、空の親 Chord Track を残した条件でも、20音すべてがキー96、Variation 1 だった。前回の「親に Chord Track なし」とも一致した。
- **P01・P02・P03・P05・P06** の MIDI は互いに全バイト一致し、開始位置から20音すべてがキー85、Variation 2。親の最初のコードを次の拍の6144に置いた P05 でも、5376からキー85だった。
- **P07** は先頭に 1CM7 を置き、P05 と同じ6144に 2C#M を置いた。5376から4音はキー72で、6144から16音がキー85。Variation 2 は両区間で続いた。先頭の 1CM7 だけを残した P04 は、20音すべてがキー72、Variation 2。
- **U00** は親に Chord Track がなく、無条件の Enter で20音すべてがキー84、Variation 2。P04・P07・U00 の MIDI は対応する前回の出力と各々全バイト一致した。

観測範囲は Group 1、4/4、Secondary / Align to Barline、上記2つの Enter を持つ構成。最初に出る音とコードの保存位置は照合できた。コードが参照される内部処理の時点は未確認。

![C00。親の再生中。子の開始 5376 Tick、Variation 1 は MIDI から確認](figures/enter-pos-14-c00-entry-0.jpg)

![C01。親の再生中。子の開始 5376 Tick、Variation 1 は MIDI から確認](figures/enter-pos-15-c01-entry-0.jpg)

![C02。親の再生中。子の開始 5376 Tick、Variation 1 は MIDI から確認](figures/enter-pos-16-c02-entry-0.jpg)

![C03。親の再生中。子の開始 5376 Tick、Variation 1 は MIDI から確認](figures/enter-pos-17-c03-entry-0.jpg)

![P00。親の再生中。子の開始 5376 Tick、Variation 1 は MIDI から確認](figures/enter-pos-18-p00-entry-0.jpg)

![P01。親の再生中。子の開始 5376 Tick、Variation 2 は MIDI から確認](figures/enter-pos-19-p01-entry-0.jpg)

![P02。親の再生中。子の開始 5376 Tick、Variation 2 は MIDI から確認](figures/enter-pos-20-p02-entry-0.jpg)

![P03。親の再生中。子の開始 5376 Tick、Variation 2 は MIDI から確認](figures/enter-pos-21-p03-entry-0.jpg)

![P04。親の再生中。子の開始 5376 Tick、Variation 2 は MIDI から確認](figures/enter-pos-22-p04-entry-0.jpg)

![P05。親の再生中。子の開始 5376 Tick、Variation 2 は MIDI から確認](figures/enter-pos-23-p05-entry-0.jpg)

![P06。親の再生中。子の開始 5376 Tick、Variation 2 は MIDI から確認](figures/enter-pos-24-p06-entry-0.jpg)

![P07。親の再生中。子の開始 5376 Tick、Variation 2 は MIDI から確認](figures/enter-pos-25-p07-entry-0.jpg)

![P07。コード変更位置より後へ進んだ画面](figures/enter-pos-26-p07-after-0.jpg)

![U00。親の再生中。子の開始 5376 Tick、Variation 2 は MIDI から確認](figures/enter-pos-27-u00-entry-0.jpg)

![C00-replay。親の再生中。子の開始 5376 Tick、Variation 1 は MIDI から確認](figures/enter-pos-28-c00-replay-entry-0.jpg)

## 画面で確認したコードと Enter

トラック名で Properties を開き、Group 1 と Flags を確認した。Flags では **Enable Control** と **Send Notifications** がオン、**Enable Play** は灰色。イベントを選択したときの Properties に、2C#M の4レベルの鍵盤が表示された。

同じ倍率と横スクロール位置で、2C#M の文字列は P01 で x=501、P02・P03・P06 で x=539、P05・P07 で x=576 から始まった。P06 の試験入力は **5568 clocks、第2小節第4拍**。その別コピーを開いて File の **Save BGDawn.sgp** を実行すると、拍の位置を保持したまま 2C#M の時刻フィールドが **5376 clocks** になった。先頭のコード、コードの各レベルのルート、Trigger の時刻とフラグは一致した。再生の P06 は原版で保存する前の入力を使った。 [文字の位置](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/chord-labels.json) · [原版で保存した SGP](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/saved/P06-native.sgp) · [保存前後の値](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/native-save.json)

C02 の子を Project Tree から開くと、第1小節の第4拍に 2C#M が見える。Pattern Part の番号 2 をクリックすると C6 付近の青い音符が消え、もう一度クリックすると戻る。縦スクロールでその下にある Var Switch Point の行に移動すると、緑の点が第1小節に2つある。第4拍の点をクリックして F11 を押すと、Var Switch Point Properties で Enter と Trigger only with Chord Change にチェックがあり、所属は Variation 2。

![親の Chord Track の Group 1](figures/enter-pos-29-52-parent-track-properties-1.jpg)

![親の Chord Track の Flags。Enable Control と Send Notifications はオン](figures/enter-pos-30-53-parent-chord-flags-1.jpg)

![P02 で選択した親の 2C#M と4レベルの鍵盤](figures/enter-pos-31-55-parent-chord-properties-1.jpg)

![P06 の別コピーで File の Save BGDawn.sgp を選択](figures/enter-pos-32-91-save-probe-file-menu-1.jpg)

![C02 の子 SSBird。第1小節の先頭の 1CM7 と第4拍の 2C#M](figures/enter-pos-33-94-child-no-export-0.jpg)

![子の Pattern Part で 2 をクリックした直後。C6 付近の青いノートが消える](figures/enter-pos-34-94-var-two-first-0.jpg)

![2 をもう一度クリックし、同じノートを表示](figures/enter-pos-35-94-var-two-only-0.jpg)

![縦スクロール後の Var Switch Point。第1小節に2点](figures/enter-pos-36-94-child-marker-preview-0.jpg)

![第4拍の点をクリックし F11。選択位置と Properties が同時に見える](figures/enter-pos-37-94-child-enter-properties-open-0.jpg)

![Variation 2 の点。Enter と Trigger only with Chord Change にチェック](figures/enter-pos-38-94-child-enter-properties-open-1.jpg)

## 終了時の状態

起動中の Producer 1件を使って全条件を採取した。Project を閉じ、Wave/MIDI Export Toolbar を非表示にし、Alternate Tempo を元の x50% に戻した。View でオンなのは Project Tree、Standard Toolbar、Status Bar、Transport Controls。13条件の作業コピーは SGP を含む素材が凍結入力と一致した。Save の確認には同じ条件から作った別コピーを使用した。 [終了時のウィンドウ](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/captures/final-windows.json) · [終了時のプロセス](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/captures/final-processes.json)

掲載画面 39 枚、MIDI 14 本。 [画像と採取元](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/published-figures.json) · [照合結果](../../../work/original-gui/SEG-14-trigger-enter-chord-positions/20261115T145333129399Z/audit.json)

![作業終了時の View の4項目](figures/enter-pos-39-97-final-view-1.jpg)
