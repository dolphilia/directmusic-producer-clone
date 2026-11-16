# SEG-14　Variation Choices のコード条件と MIDI 出力

[調査計画](README.md) · [行選択と Enable](seg-14-variation-choices-rows.md) · [再生順と Var Switch Point](seg-14-variation-playback.md) · [内蔵 Pattern と外部 Style の選択](seg-14-variation-style-reference.md) · [Root・Type・Dest の再試聴](seg-14-variation-criteria-replay.md) · [試験素材](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/fixture.json) · [MIDI のイベント](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/measurements.json) · [画像の番号と位置線](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/frames.json) · [保存・画像の照合](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親と子のウィンドウを最大化した。全景は1280×752 px。View の **Project Tree、Standard Toolbar、Status Bar、Transport Controls** を表示し、書き出し時だけ **Wave/MIDI Export Toolbar** を加えた。青い光と黒い矢印は操作ツールの表示。座標の原点は全景の左上。

## 試験素材と操作

既存の PatternExtra を別の作業フォルダーに複製し、Project 内の Segment 30点を用意した。各 Segment は6小節、1/4、100 BPM、Pattern Part 1本、PChannel 11。Chord Track Properties の **Key** は Key Root **C**、Key Signature **0 #'s**。コードは第1小節頭、コードが変わる条件では第3小節頭（1536 tick、1.200秒）にも置いた。Part には CC 曲線を置いていない。Variation 1、2、3、4 を区別するため、MIDI キーをそれぞれ **60、64、67、72** に固定した。全条件でノート開始位置は384、1920、3456 tick（0.300、1.500、2.700秒）、長さ280 tick、Velocity 88。3行の条件ではキー72のノートを省いた。 [素材の生成手順](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/prepare_conditions.py)

![Segment の Pattern Part 上段。右端の音符と疑問符で表を開く](figures/var-chord-01-04-f1c-editor-0.jpg)

![Chord Track Properties の Key。Key Root C、Key Signature 0 #'s](figures/var-chord-02-50-c-major-key-1.jpg)

1. Project Tree の Segment を開き、Pattern Part 上段の音符と疑問符のボタンを押す。Variation Choices が別の子ウィンドウで開く。
2. Functions、Root、Type、Dest の順に並ぶ。条件が有効なセルは黒字、外したセルは薄い字、無効行は網掛け。下表で対象とした列群では、有効行ごとに指定した条件だけ黒字にした。他の列群は全セルを黒字にした。表を閉じて Segment エディターに戻る。
3. **View > Wave/MIDI Export Toolbar** を表示。MIDI 側の **…**（288, 120）で保存先を指定し、右の赤い MIDI ボタン（310, 119）で待機させた。Transport Controls の先頭再生ボタン（174, 88）を押し、終了後に MIDI ファイルを確認する。Tempo Modifier は x100%。終了後は Wave/MIDI Export Toolbar を外し、Project を閉じて x50% に戻した。
4. 再生中は Pattern Part の赤い番号と赤い縦の位置線を別々に撮影した。MIDI の分解能は四分音符あたり768 tick。表の赤い番号は主にコード変更の直前を狙ったフレームから採り、番号の切替時刻が重要な箇所は Status Bar の **Offset** を併記した。各試行の撮影要求時刻と取得時刻は元画像の記録に残した。 [採取フレームの集計](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/frames.json)

![Wave/MIDI Export Toolbar を表示した状態](figures/var-chord-03-10-export-ready-layout-0.jpg)

![MIDI 書き出し先の指定](figures/var-chord-04-q1c-filename-1.jpg)

![Q1C.mid を指定し、先頭再生を待つ状態](figures/var-chord-05-q1c-armed-0.jpg)

![Q1C の自然終了後](figures/var-chord-06-q1c-end-0.jpg)

## Functions

行1から順に **I・V・i・IV**。C メジャー、G メジャー、C マイナー、F メジャーで行1、2、3、4が赤くなり、対応するキーが3回ずつ出力された。D メジャーの試行は、この4行に黒字の II がなく、初回は1、同じ素材の再試聴では2が赤くなった。このときはどちらの回も選ばれた行のキーを3回出力した。

![Functions の行1〜4を I・V・i・IV にした表](figures/var-chord-07-17-functions-correct-grid-0.jpg)

| 試行 | 入力と操作 | 赤い番号 | MIDI キー（384／1920／3456 tick） |
| --- | --- | --- | --- |
| Q1C | C メジャー | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q1C.mid) |
| Q2G | G メジャー | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q2G.mid) |
| Q3Cm | C マイナー | 3 | [67 → 67 → 67](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q3Cm.mid) |
| Q4F | F メジャー | 4 | [72 → 72 → 72](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q4F.mid) |
| Q5D | D メジャー | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q5D.mid) |
| Q5D-replay | D メジャー、再試聴 | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q5D-replay.mid) |

![Q1C。C メジャー。赤い番号1](figures/var-chord-08-q1c-before-0.jpg)

![Q2G。G メジャー、保存した変更を加える前。赤い番号2](figures/var-chord-09-q2g-before-0.jpg)

![Q3Cm。C マイナー。赤い番号3](figures/var-chord-10-q3cm-before-0.jpg)

![Q4F。F メジャー。赤い番号4](figures/var-chord-11-q4f-before-0.jpg)

![Q5D。D メジャー。赤い番号1](figures/var-chord-12-q5d-before-0.jpg)

![Q5D-replay。D メジャー、再試聴。赤い番号2](figures/var-chord-13-q5d-replay-before-0.jpg)

### 第3小節で C から G に変える

Var Switch Point の有無にかかわらず、MIDI のキーは **60 → 64 → 64**。Var Switch Point を置いた Q7 は第3小節頭の同じグリッドに無条件の Entry と Exit があり、ともに Variation 1〜4を対象にした。Q6 の Part には Var Switch Point がない。

画像では Q6 の **Offset 1.132秒** と Q7 の **1.056秒** で、位置線が第3小節の左側にあり、番号2がすでに赤い。両試行とも取得した4枚の再生中フレームはすべて番号2。第1音のキー60は MIDI で確認した。画面上の番号が1から2に変わった瞬間は撮れていない。

| 試行 | 入力と操作 | 赤い番号 | MIDI キー（384／1920／3456 tick） |
| --- | --- | --- | --- |
| Q6CtoG | C→G、Var Switch Point なし | 2 | [60 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q6CtoG.mid) |
| Q7CtoGMark | C→G、第3小節に Entry と Exit | 2 | [60 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q7CtoGMark.mid) |

![Q6CtoG。C→G、Var Switch Point なし。赤い番号2、Offset 1.132秒](figures/var-chord-14-q6ctog-before-0.jpg)

![Var Switch Point なし。第3小節に入ったあとも番号2が赤い](figures/var-chord-15-q6ctog-after-change-0.jpg)

![Q7CtoGMark。C→G、第3小節に Entry と Exit。赤い番号2、Offset 1.056秒](figures/var-chord-16-q7ctogmark-before-0.jpg)

![Var Switch Point あり。第3小節の Entry と Exit と赤い番号2](figures/var-chord-17-q7ctogmark-after-change-0.jpg)

### ノートの表示と単独試聴

保存値の表示マスクを0にした Q8・Q9 は、再生前も再生中もピアノロールにノートを描かなかった。再生中の番号は C で1、G で2が赤くなり、MIDI もそれぞれキー60と64を出力した。Q1 は C のまま番号2をダブルクリックすると、番号2に属する3音がピアノロールに残った。その状態の再生は赤い番号2、キー64だった。この操作は保存していない。

| 試行 | 入力と操作 | 赤い番号 | MIDI キー（384／1920／3456 tick） |
| --- | --- | --- | --- |
| Q8CNoView | C メジャー、表示マスク0 | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q8CNoView.mid) |
| Q9GNoView | G メジャー、表示マスク0 | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q9GNoView.mid) |
| Q1C-explicit-two | C メジャー、番号2をダブルクリック | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q1C-explicit-two.mid) |

![Q8 の再生前。番号1〜4と空のロール](figures/var-chord-18-q8cnoview-armed-0.jpg)

![Q8CNoView。C メジャー、表示マスク0。赤い番号1](figures/var-chord-19-q8cnoview-before-0.jpg)

![Q9GNoView。G メジャー、表示マスク0。赤い番号2](figures/var-chord-20-q9gnoview-before-0.jpg)

![番号2をダブルクリックした Q1。表示中の音は1段](figures/var-chord-21-71-q1-isolated-two-0.jpg)

![Q1C-explicit-two。C メジャー、番号2をダブルクリック。赤い番号2](figures/var-chord-22-q1c-explicit-two-before-0.jpg)

## Root

行1から順に **S・b・#**。調の設定は C に固定し、コードのルートだけを変えた。ルート1の素材名は R2Db、エディター上のコード表示は **1C#M**。C の初回は番号3、同じ素材を再試聴すると番号1になった。ルート1・6は各1回の試聴で、赤い番号と出力キーは下表のとおり。

![Root の行1〜3を S・b・# にした表](figures/var-chord-23-21-root-conditions-table-0.jpg)

| 試行 | 入力と操作 | 赤い番号 | MIDI キー（384／1920／3456 tick） |
| --- | --- | --- | --- |
| R1C | C メジャー | 3 | [67 → 67 → 67](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/R1C.mid) |
| R1C-replay | C メジャー、再試聴 | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/R1C-replay.mid) |
| R2Db | C♯ メジャー、ルート1 | 3 | [67 → 67 → 67](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/R2Db.mid) |
| R3Fs | F♯ メジャー、ルート6 | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/R3Fs.mid) |

![R1C。C メジャー。赤い番号3](figures/var-chord-24-r1c-before-0.jpg)

![R1C-replay。C メジャー、再試聴。赤い番号1](figures/var-chord-25-r1c-replay-before-0.jpg)

![R2Db。C♯ メジャー、ルート1。赤い番号3](figures/var-chord-26-r2db-before-0.jpg)

![R3Fs。F♯ メジャー、ルート6。赤い番号2](figures/var-chord-27-r3fs-before-0.jpg)

## Type

行1から順に **tri・6.7・Com**。コードのルートは C のまま構成音を変更した。三和音は C・E・G、M7 は B を追加、M9 はさらに上の D を追加。三和音を同じ素材で再試聴すると、初回の2から1に変わった。

![Type の行1〜3を tri・6.7・Com にした表](figures/var-chord-28-24-type-conditions-table-0.jpg)

| 試行 | 入力と操作 | 赤い番号 | MIDI キー（384／1920／3456 tick） |
| --- | --- | --- | --- |
| T1Tri | C メジャー三和音 | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/T1Tri.mid) |
| T1Tri-replay | C メジャー三和音、再試聴 | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/T1Tri-replay.mid) |
| T2Maj7 | C M7 | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/T2Maj7.mid) |
| T3Maj9 | C M9 | 3 | [67 → 67 → 67](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/T3Maj9.mid) |

![T1Tri。C メジャー三和音。赤い番号2](figures/var-chord-29-t1tri-before-0.jpg)

![T1Tri-replay。C メジャー三和音、再試聴。赤い番号1](figures/var-chord-30-t1tri-replay-before-0.jpg)

![T2Maj7。C M7。赤い番号2](figures/var-chord-31-t2maj7-before-0.jpg)

![T3Maj9。C M9。赤い番号3](figures/var-chord-32-t3maj9-before-0.jpg)

## Dest

行1から順に **→ I・→ V・→ Oth**。第1小節は F メジャー。第3小節を C メジャー・G メジャー・A マイナーに変える3条件と、F メジャーのままの1条件を用意した。F→C の初回は2、再試聴は1。両回とも1試行内の3音は同じキーだった。同じ入力で初回と再試聴が一致しなかった Root・Type・Dest については、条件名だけで選択番号を決められるか、追加の対照が必要。

![DirectMusic 形式の Dest。行1〜3を → I・→ V・→ Oth にした表](figures/var-chord-33-42-dest-correct-grid-0.jpg)

| 試行 | 入力と操作 | 赤い番号 | MIDI キー（384／1920／3456 tick） |
| --- | --- | --- | --- |
| Z1FtoC | F→C | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Z1FtoC.mid) |
| Z1FtoC-replay | F→C、再試聴 | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Z1FtoC-replay.mid) |
| Z2FtoG | F→G | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Z2FtoG.mid) |
| Z3FtoAm | F→Am | 3 | [67 → 67 → 67](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Z3FtoAm.mid) |
| Z4Falone | F のみ | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Z4Falone.mid) |

![Z1FtoC。F→C。赤い番号2](figures/var-chord-34-z1ftoc-before-0.jpg)

![Z1FtoC-replay。F→C、再試聴。赤い番号1](figures/var-chord-35-z1ftoc-replay-before-0.jpg)

![Z2FtoG。F→G。赤い番号2](figures/var-chord-36-z2ftog-before-0.jpg)

![Z3FtoAm。F→Am。赤い番号3](figures/var-chord-37-z3ftoam-before-0.jpg)

![Z4Falone。F のみ。赤い番号1](figures/var-chord-38-z4falone-before-0.jpg)

## Functions を編集して保存する

G メジャーの Q2G を開き、Variation Choices で行2の I をオン、行2の V をオフ、行4の V をオンにした。MIDI ツールバー表示時の座標は順に (234, 178)、(475, 178)、(475, 214)。オンにしたセルは黒字、オフにしたセルは薄い字になった。行4の既存の IV は残した。**File > Save Q2G.sgp** で保存し、先頭再生した。続けて同じ Producer プロセス内で Project を閉じて開き直し、表と MIDI を再取得した。

編集前は行2が赤くキー64。編集直後と再読込後はともに行1が赤くキー60だった。表では行4の IV と V が黒字のまま残った。保存値は行2が 0x7FE00010 → 0x7FE00001、行4が 0x7FE00008 → 0x7FE00018。保存で Part の GUID が変わり、PartRef も同じ GUID を参照した。ノートは同時刻の格納順が変わったが、所属・時刻・長さ・キー・Velocity を含む記録の集合は一致。Chord の名前欄で文字列終端後のバイトが変わり、表示名と構成音、ルート、時刻は一致した。 [保存ファイル](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/saved/Q2G-v-to-row4.sgp) · [保存値の照合](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/audit.json)

| 試行 | 入力と操作 | 赤い番号 | MIDI キー（384／1920／3456 tick） |
| --- | --- | --- | --- |
| Q2G | G メジャー、編集前 | 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q2G.mid) |
| Q2G-edited | G メジャー、編集・保存直後 | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q2G-edited.mid) |
| Q2G-reopened | G メジャー、Project 再読込後 | 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/midi/Q2G-reopened.mid) |
![編集前。行2は V、行4は IV](figures/var-chord-39-53-q2-before-move-v-0.jpg)

![行2で I をオン。I と V が黒字](figures/var-chord-40-54-row2-i-on-0.jpg)

![行2で V をオフ。I が黒字](figures/var-chord-41-55-row2-v-off-0.jpg)

![行4で V をオン。IV と V が黒字](figures/var-chord-42-56-row4-v-on-0.jpg)

![編集後の表。行2に I、行4に IV と V](figures/var-chord-43-57-q2-after-move-v-0.jpg)

![File メニューの Save Q2G.sgp](figures/var-chord-44-58-q2-save-file-menu-1.jpg)

![Q2G-edited。G メジャー、編集・保存直後。赤い番号1](figures/var-chord-45-q2g-edited-before-0.jpg)

![Project 再読込後。行4の IV と V を保持](figures/var-chord-46-66-q2-reopened-table-0.jpg)

![Q2G-reopened。G メジャー、Project 再読込後。赤い番号1](figures/var-chord-47-q2g-reopened-before-0.jpg)

## 表と保存ビットを合わせた経緯

最初の Functions 素材 F では、保存ビットを画面と同じ並びと仮定した。実機の表では行1〜4が **I・vi・II・iii** だったため、ビット **0・4・7・3** を使って **I・V・i・IV** の Q に作り直した。最初の Dest 素材 D では、行1と2が列数の少ない IMA 形式になった。ビット29（0x20000000）を保持し、列のビットを27・28・30に分けた Z は有効3行とも DirectMusic の列構成になった。F と D の校正用 MIDI 10本も試験素材と合わせて残した。

![校正用の Functions。保存ビットを画面の順と仮定した表](figures/var-chord-48-06-functions-grid-0.jpg)

![校正用の Dest。1・2行と3行で列構成が異なる表](figures/var-chord-49-33-dest-conditions-table-0.jpg)

## 記録と再開時の状態

G メジャーで行4を V のみと IV＋V にした比較を追加した。Play の2方式と Reset、番号4だけの表示、Project 再読込後の初回を照合した。 [単一条件・複合条件と再生順](seg-14-variation-condition-order.md)

本文は原版コピーの画面 51 枚と原版の MIDI 書き出し 36 本（比較用26本、校正用10本）の記録。発音時刻とキーの比較には MIDI を使用した。保存した表は同じプロセスで Project を再読込して照合した。最終確認では Producer は1プロセスで応答中、Project は閉じ、View は先頭に挙げた4項目を表示していた。 [画像の対応表](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/published-figures.json) · [操作と起動状態](../../../work/original-gui/SEG-14-variation-chord-criteria/20261115T085919963Z/run.json)

![調査後の View。表示は4項目](figures/var-chord-50-75-final-view-1.jpg)

![調査後。Project を閉じた Producer](figures/var-chord-51-77-final-idle-0.jpg)
