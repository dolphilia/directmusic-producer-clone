# SEG-14　Pattern Part の Play 3方式と有限ループ

[調査計画](README.md) · [in order from first と単独試聴](seg-14-variation-order.md) · [コード条件と Play・Reset](seg-14-variation-condition-order.md) · [比較用素材](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/fixture.json) · [MIDI のイベント](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/measurements.json) · [画像の番号と位置線](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/frames.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親と子を最大化。全景は1280×752 px。青い光と黒い矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示し、MIDI を取得する間だけ Wave/MIDI Export Toolbar を追加。試聴中の Tempo Modifier は x100%。

## Play の入口と保存値

Segment エディターで PChannel 11 のヘッダーをクリックして **F11**。**Pattern Track Properties > Part > Variations > Play** で候補を開く。試聴素材の **Lock ID** は None、**Length** は1 Bar(s)。候補は上から **in random order、in order from first、in order from random、with no repeats、by shuffling**。

確認用文書 ModeSetup で後ろ3方式を1つずつ選び、Properties を閉じて **File > Save ModeSetup.sgp**。同じ PartRef の Play を表の値として採取した。**Reset Variation Order on Play** は同じ Properties の **Pattern** タブにある。

| Play | PartRef の保存値 | 画面から保存した試験版 |
| --- | --- | --- |
| in order from random | 2 | [ModeSetup.sgp](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/saved/OrderRandom.sgp) |
| with no repeats | 3 | [ModeSetup.sgp](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/saved/NoRepeats.sgp) |
| by shuffling | 4 | [ModeSetup.sgp](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/saved/Shuffle.sgp) |

![Play の5候補](figures/var-mode-01-07-play-list-2.jpg)

![in order from random を選択](figures/var-mode-02-08-in-order-from-random-1.jpg)

![with no repeats を選択](figures/var-mode-03-13-no-repeats-1.jpg)

![by shuffling を選択](figures/var-mode-04-18-shuffling-1.jpg)

![Play を選んで File > Save ModeSetup.sgp](figures/var-mode-05-orderrandom-file-menu-1.jpg)

## 同じ Part を使った12条件

Segment は3小節、Pattern と Part は1小節、1/4・4グリッド・100 BPM。第1小節に C メジャー。Variation 1〜4のコード条件と表示はすべてオン。PChannel 11 に、4つの Variation の区別用としてキー **60、64、67、72** を割り当てた。各ノートは第2グリッド（192 tick、0.150秒）、長さ192 tick、Velocity 88。CC、Var Switch Point と途中のコード変更はない。Play 3方式、Reset オフ／オン、Repeat 0／5 の組み合わせで12点を用意した。試聴時には4段のノートを表示した。第2・3小節の灰色の領域にもノートの反復表示がある。 [素材生成とファイルの照合](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/prepare_modes.py)

Project Tree のファイル行の下にある Segment の項目を選択し、**F11 > Segment Properties > Loop** で範囲を確認した。**Repeat 5**、Music Time Looping の **Start 1:1:1:0**、**End 2:1:1:0**。Infinite と Clock Time Looping はオフ。第1小節を計6回通り、第2・3小節へ進む。MIDI 上のループ境界は 768、1536、2304、3072、3840 tick。Repeat 0 は3音、Repeat 5 は8音。いずれも書き出し上の Note On は最初の192 tick から768 tick間隔。試聴時間はそれぞれ約1.8秒と4.8秒。

![Part と Pattern が1小節。第2・3小節はノートの反復表示](figures/var-mode-06-22-order-random-off-edit-0.jpg)

![Part タブ。Play、Lock ID、Length](figures/var-mode-07-orderrandomoff-part-tab-1.jpg)

![Pattern タブ。Reset オフ](figures/var-mode-08-orderrandomoff-pattern-tab-1.jpg)

![同じ Pattern タブ。Reset オン](figures/var-mode-09-orderrandomon-pattern-tab-1.jpg)

![Segment Properties の Loop。Repeat 5、1:1:1:0〜2:1:1:0](figures/var-mode-10-32-loop-range-loop-tab-1.jpg)

## 先頭再生を6回続けた場合

Wave/MIDI Export Toolbar の MIDI 側の **…**（288, 120）で出力先を指定し、赤い書き出しボタン（310, 119）で待機。Transport Controls の **Play From Start**（174, 88）で開始し、各回を自然終了まで待った。素材を開いてから、表示中の4つの Variation とコードをそのままにして同じ入口を6回使った。

表の数字は、キー60・64・67・72を対応する Variation 1・2・3・4に戻した値。各数字から個別の MIDI を開ける。Repeat 0 の36回は、1回の中の3音が同じ番号だった。第2・3小節で Pattern の表示が反復しても、その試聴中の番号は続いた。

**in order from random** は Reset オフで **2→4→2→4→2→4**、オンで **2→3→1→1→2→2**。**with no repeats** はオフの初回と2回目がともに3、オンの2〜4回目がすべて1だった。**by shuffling** のオンも3・4回目がともに3だった。ここでの「回」は、同じ Segment に対して Play From Start を押した回数。

| Play | Reset | 1回目 | 2回目 | 3回目 | 4回目 | 5回目 | 6回目 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| in order from random | オフ | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOff-01.mid) | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOff-02.mid) | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOff-03.mid) | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOff-04.mid) | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOff-05.mid) | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOff-06.mid) |
| in order from random | オン | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOn-01.mid) | [3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOn-02.mid) | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOn-03.mid) | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOn-04.mid) | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOn-05.mid) | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOn-06.mid) |
| with no repeats | オフ | [3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOff-01.mid) | [3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOff-02.mid) | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOff-03.mid) | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOff-04.mid) | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOff-05.mid) | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOff-06.mid) |
| with no repeats | オン | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOn-01.mid) | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOn-02.mid) | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOn-03.mid) | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOn-04.mid) | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOn-05.mid) | [3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOn-06.mid) |
| by shuffling | オフ | [3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOff-01.mid) | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOff-02.mid) | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOff-03.mid) | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOff-04.mid) | [3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOff-05.mid) | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOff-06.mid) |
| by shuffling | オン | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOn-01.mid) | [2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOn-02.mid) | [3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOn-03.mid) | [3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOn-04.mid) | [4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOn-05.mid) | [1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOn-06.mid) |

![OrderRandomOff-01。先頭再生の1回目。赤い番号2](figures/var-mode-11-orderrandomoff-01-early-0.jpg)

![OrderRandomOff-02。先頭再生の2回目。赤い番号4](figures/var-mode-12-orderrandomoff-02-early-0.jpg)

![OrderRandomOff-06。先頭再生の6回目。赤い番号4](figures/var-mode-13-orderrandomoff-06-early-0.jpg)

![OrderRandomOn-01。先頭再生の1回目。赤い番号2](figures/var-mode-14-orderrandomon-01-early-0.jpg)

![OrderRandomOn-02。先頭再生の2回目。赤い番号3](figures/var-mode-15-orderrandomon-02-early-0.jpg)

![OrderRandomOn-06。先頭再生の6回目。赤い番号2](figures/var-mode-16-orderrandomon-06-early-0.jpg)

![NoRepeatsOff-01。先頭再生の1回目。赤い番号3](figures/var-mode-17-norepeatsoff-01-early-0.jpg)

![NoRepeatsOff-02。先頭再生の2回目。赤い番号3](figures/var-mode-18-norepeatsoff-02-early-0.jpg)

![NoRepeatsOff-06。先頭再生の6回目。赤い番号4](figures/var-mode-19-norepeatsoff-06-early-0.jpg)

![NoRepeatsOn-01。先頭再生の1回目。赤い番号4](figures/var-mode-20-norepeatson-01-early-0.jpg)

![NoRepeatsOn-02。先頭再生の2回目。赤い番号1](figures/var-mode-21-norepeatson-02-early-0.jpg)

![NoRepeatsOn-06。先頭再生の6回目。赤い番号3](figures/var-mode-22-norepeatson-06-early-0.jpg)

![ShuffleOff-01。先頭再生の1回目。赤い番号3](figures/var-mode-23-shuffleoff-01-early-0.jpg)

![ShuffleOff-02。先頭再生の2回目。赤い番号1](figures/var-mode-24-shuffleoff-02-early-0.jpg)

![ShuffleOff-06。先頭再生の6回目。赤い番号4](figures/var-mode-25-shuffleoff-06-early-0.jpg)

![ShuffleOn-01。先頭再生の1回目。赤い番号1](figures/var-mode-26-shuffleon-01-early-0.jpg)

![ShuffleOn-02。先頭再生の2回目。赤い番号2](figures/var-mode-27-shuffleon-02-early-0.jpg)

![ShuffleOn-06。先頭再生の6回目。赤い番号1](figures/var-mode-28-shuffleon-06-early-0.jpg)

## 第1小節で5回折り返す場合

各素材を先頭から2回再生した。画面の **Elapsed** はその試聴の経過、**Offset** は Segment 内の位置を示す。折り返し中は赤い位置線が第1小節へ戻り、ループを出た後に第2・3小節へ進む。番号と位置線はそれぞれ画像で確認した。

**in order from random** の Reset オフでは、2回とも最初の小節を通る6音が **1→3→1→3→1→3**、続く第2・3小節はともに3。Reset オンの2回目は **4→2→4→2→4→2**、第2・3小節はともに2だった。

**with no repeats** の Reset オフでは、1回目が **3→1→1→1→1→1** で、2回目は **3→2→1→2→4→2**。**by shuffling** の Reset オンでも、1回目は **2→3→2→4→2→4**、2回目は **4→3→1→3→4→3**。有限ループの12回すべてで、最後の折り返しの小節を含めた末尾3音は同じ番号だった。

OrderRandomOffL の1回目では、**Elapsed 1.111秒／Offset 0.510秒** と、それより後の **1.260秒／0.060秒** の両方で赤い3。後者では位置線が第1小節の左端近くに戻っていた。MIDI の第3音は **1728 tick（1.350秒）** で番号1。ループを抜けた **3.685秒／0.684秒** では位置線が第2小節にあり、赤い3を表示していた。

| Play | Reset | 1回目の8音 | 2回目の8音 |
| --- | --- | --- | --- |
| in order from random | オフ | [1→3→1→3→1→3→3→3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOffL-01.mid) | [1→3→1→3→1→3→3→3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOffL-02.mid) |
| in order from random | オン | [1→3→1→3→1→3→3→3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOnL-01.mid) | [4→2→4→2→4→2→2→2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/OrderRandomOnL-02.mid) |
| with no repeats | オフ | [3→1→1→1→1→1→1→1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOffL-01.mid) | [3→2→1→2→4→2→2→2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOffL-02.mid) |
| with no repeats | オン | [4→4→3→4→1→1→1→1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOnL-01.mid) | [3→1→4→1→3→2→2→2](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/NoRepeatsOnL-02.mid) |
| by shuffling | オフ | [2→1→1→3→2→1→1→1](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOffL-01.mid) | [3→2→4→2→2→4→4→4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOffL-02.mid) |
| by shuffling | オン | [2→3→2→4→2→4→4→4](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOnL-01.mid) | [4→3→1→3→4→3→3→3](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/midi/ShuffleOnL-02.mid) |

![OrderRandomOffL-01。Elapsed 1.111秒、Offset 0.510秒。赤い番号3](figures/var-mode-29-orderrandomoffl-01-early-0.jpg)

![OrderRandomOffL-01。Elapsed 1.260秒、Offset 0.060秒。赤い番号3](figures/var-mode-30-orderrandomoffl-01-first-fold-0.jpg)

![OrderRandomOffL-01。第1小節に位置線が戻った別の採取点。赤い番号1](figures/var-mode-31-orderrandomoffl-01-third-fold-0.jpg)

![OrderRandomOffL-01。Elapsed 3.685秒、Offset 0.684秒。赤い番号3](figures/var-mode-32-orderrandomoffl-01-tail-0.jpg)

![OrderRandomOffL-02。Repeat 5 の2回目。赤い番号3](figures/var-mode-33-orderrandomoffl-02-first-fold-0.jpg)

![OrderRandomOnL-01。Repeat 5 の1回目。赤い番号3](figures/var-mode-34-orderrandomonl-01-first-fold-0.jpg)

![OrderRandomOnL-02。Repeat 5 の2回目。赤い番号4](figures/var-mode-35-orderrandomonl-02-first-fold-0.jpg)

![OrderRandomOnL-01。後半の採取点。赤い番号3](figures/var-mode-36-orderrandomonl-01-tail-0.jpg)

![NoRepeatsOffL-01。Repeat 5 の1回目。赤い番号1](figures/var-mode-37-norepeatsoffl-01-first-fold-0.jpg)

![NoRepeatsOffL-02。Repeat 5 の2回目。赤い番号2](figures/var-mode-38-norepeatsoffl-02-first-fold-0.jpg)

![NoRepeatsOffL-01。後半の採取点。赤い番号1](figures/var-mode-39-norepeatsoffl-01-tail-0.jpg)

![NoRepeatsOnL-01。Repeat 5 の1回目。赤い番号4](figures/var-mode-40-norepeatsonl-01-first-fold-0.jpg)

![NoRepeatsOnL-02。Repeat 5 の2回目。赤い番号4](figures/var-mode-41-norepeatsonl-02-first-fold-0.jpg)

![NoRepeatsOnL-01。後半の採取点。赤い番号1](figures/var-mode-42-norepeatsonl-01-tail-0.jpg)

![ShuffleOffL-01。Repeat 5 の1回目。赤い番号3](figures/var-mode-43-shuffleoffl-01-first-fold-0.jpg)

![ShuffleOffL-02。Repeat 5 の2回目。赤い番号2](figures/var-mode-44-shuffleoffl-02-first-fold-0.jpg)

![ShuffleOffL-01。後半の採取点。赤い番号1](figures/var-mode-45-shuffleoffl-01-tail-0.jpg)

![ShuffleOnL-01。Repeat 5 の1回目。赤い番号4](figures/var-mode-46-shuffleonl-01-first-fold-0.jpg)

![ShuffleOnL-02。Repeat 5 の2回目。赤い番号3](figures/var-mode-47-shuffleonl-02-first-fold-0.jpg)

![ShuffleOnL-01。後半の採取点。赤い番号4](figures/var-mode-48-shuffleonl-01-tail-0.jpg)

## 観測範囲と終了時の状態

観測は前面の Segment エディターで、内蔵 Pattern の Variation 1〜4を表示した状態の先頭再生。付属ヘルプが説明する各方式の順序と対照できるよう、Segment の再試聴と、1回の試聴内の折り返しを上の表に記した。Style から再生した場合は追試に残る。後続の比較では、Producer を12回起動し直し、初回から4回目までの番号と Reset を照合した。 [Pattern Part の Play 3方式と起動直後の Reset](seg-14-variation-play-restarts.md) [原版ヘルプの Part Properties](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/partproperties.htm)

掲載画面 50 枚、MIDI 48 本。MIDI は768 tick／四分音符。画像の取得要求時刻を記録し、本文で秒を示した場面は画像の Status Bar から読んだ。終了時の Producer は1プロセスで応答。Project を閉じ、View の表示は調査用の4項目、Tempo Modifier は開始時の x50% に戻した。 [画面と元画像の対応](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/published-figures.json) · [照合結果](../../../work/original-gui/SEG-14-variation-play-modes/20261115T101135890Z/audit.json)

![終了時の View。表示した4項目](figures/var-mode-49-93-final-view-1.jpg)

![Project を閉じた Producer、x50%](figures/var-mode-50-95-final-idle-0.jpg)
