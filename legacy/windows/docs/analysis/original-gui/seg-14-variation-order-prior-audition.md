# SEG-14　in order from first と全表示再生前の操作

[調査計画](README.md) · [起動直後と再読込の比較](seg-14-variation-reset-restart.md) · [複数の Segment を順に試聴した前回](seg-14-variation-condition-order.md#in-order-from-first) · [試験素材](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/fixture.json) · [全 MIDI イベント](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/measurements.json)

2026-11-16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900。採取範囲は **1166×352 px**。スクリーンキーボードの下へ移動して撮影した。太い矢印と青い光は操作ツールの表示。通常の View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。MIDI の採取時だけ Wave/MIDI Export Toolbar を追加し、試聴速度は x100% にそろえた。

## 同じ2文書で先行操作を切り替える

対象の **G4BothOrdOff** と、先に開く側の **G4OnlyOrdOff** を同じ作業用 Project に入れた。どちらも6小節、1/4、100 BPM、G メジャー、PChannel 11、Play は **in order from first**、Lock ID は None。Segment と Part の GUID はそれぞれ別。Variation 1〜4の音高はキー60・64・67・72。対象の Functions は I、I、i、IV＋V。先に開く側は I、I、i、V。

対象は Reset オンとオフで Pattern ヘッダー1バイトだけが異なる。同じ名前を使うため、オンの試行でも画面には **G4BothOrdOff** と出る。先に開く側は全試行で同じ Reset オフ。比較する10条件は、Reset オフとオンを各1回の別起動で実施した。各起動前に0件、起動後に1件をプロセス一覧とウィンドウ ID で確認した。 [素材の作成と識別子](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/prepare_prior_audition.py)

![D0。別起動して Project を開く前](figures/var-prec-01-d0-launch-idle-0.jpg)

![同じ Project に対象と先行側の2つの Segment](figures/var-prec-02-d0-target-editor-0.jpg)

![MIDI を採る間だけ Wave/MIDI Export Toolbar を追加](figures/var-prec-03-d0-export-view-1.jpg)

![D0 の初回。出力ファイルを指定して待機](figures/var-prec-04-d0-full-first-armed-0.jpg)

![対象の Part。in order from first、Lock ID は None](figures/var-prec-05-d0-part-tab-1.jpg)

![対象の Reset オフ](figures/var-prec-06-d0-pattern-tab-1.jpg)

![対象の Reset オン](figures/var-prec-07-d1-pattern-tab-1.jpg)

## 最初の全表示再生までの経路

対象を開く前の操作と、対象を開いた後の表示操作を個別に試した。全条件で最後に対象の **1〜4を表示**し、**Play From Start** から自然終了する試聴を2回行った。表の各番号は MIDI へのリンク。

1. **D** は対象を直接開く。
2. **O** は G4OnlyOrdOff のエディターを開き、再生せず対象へ切り替える。
3. **P** は G4OnlyOrdOff を全表示で1回再生し、自然終了後に対象へ切り替える。
4. **W** は G4OnlyOrdOff を全表示で2回、4だけの表示で1回、全表示を戻して1回再生し、対象へ切り替える。前回の Reset オフの比較で対象を開く直前に使った4手順。
5. **T** は対象の上段番号 **4** をダブルクリックして単独表示。再生せず **1、2、3** をクリックし、全表示に戻す。
6. **S** は対象の **4** を単独表示して1回再生し、自然終了後に **1、2、3** をクリックして全表示に戻す。
7. **R** は対象の番号ボタンと同じ横位置を **4、1、2、3** の順でクリックする。ルーラーでは位置がグリッドに揃ったため、続けてピアノロールの空き行でも同じ横位置を指定し、番号ボタンを押したときの Offset に合わせた。Variation 1〜4の表示は維持する。
8. **C** は対象から音符と疑問符のボタンで **Variation Choices** を開き、条件を編集せず子ウィンドウ右上の × で戻る。今回の先行操作にこの経路を加えたのは、以前の初回録音前に同じ開閉があったため。 [以前の開く操作](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/captures/G4BothOrdOff-open-choices.json) · [以前の閉じる操作](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/captures/G4BothOrdOff-leave-choices.json)
9. **L** は対象のルーラーで **4、1、2、3** の横位置をクリックする。フォーカスはルーラーに置く。
10. **H** は左の Pattern Part 見出しを1回押す。Variation 1〜4を表示したまま、Offset を0秒に保つ。

| ケース | 対象の Reset | 先行操作 | 先行試聴の番号 | 対象の全表示初回 | 全表示再試聴 |
| --- | --- | --- | --- | ---: | ---: |
| [D0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/D0/PatternExtra/G4BothOrdOff.sgp) | オフ | 対象へ直接 | — | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/D0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/D0-full-again.mid) |
| [D1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/D1/PatternExtra/G4BothOrdOff.sgp) | オン | 対象へ直接 | — | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/D1-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/D1-full-again.mid) |
| [O0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/O0/PatternExtra/G4BothOrdOff.sgp) | オフ | 別 Segment を開く | — | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/O0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/O0-full-again.mid) |
| [O1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/O1/PatternExtra/G4BothOrdOff.sgp) | オン | 別 Segment を開く | — | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/O1-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/O1-full-again.mid) |
| [P0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/P0/PatternExtra/G4BothOrdOff.sgp) | オフ | 別 Segment を1回 | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/P0-prior-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/P0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/P0-full-again.mid) |
| [P1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/P1/PatternExtra/G4BothOrdOff.sgp) | オン | 別 Segment を1回 | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/P1-prior-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/P1-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/P1-full-again.mid) |
| [W0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/W0/PatternExtra/G4BothOrdOff.sgp) | オフ | 別 Segment を4回 | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W0-prior-first.mid) → [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W0-prior-again.mid) → [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W0-prior-only4.mid) → [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W0-prior-restored.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W0-full-again.mid) |
| [W1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/W1/PatternExtra/G4BothOrdOff.sgp) | オン | 別 Segment を4回 | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W1-prior-first.mid) → [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W1-prior-again.mid) → [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W1-prior-only4.mid) → [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W1-prior-restored.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W1-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/W1-full-again.mid) |
| [T0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/T0/PatternExtra/G4BothOrdOff.sgp) | オフ | 対象の表示だけ切替 | — | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/T0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/T0-full-again.mid) |
| [T1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/T1/PatternExtra/G4BothOrdOff.sgp) | オン | 対象の表示だけ切替 | — | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/T1-full-first.mid) | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/T1-full-again.mid) |
| [S0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/S0/PatternExtra/G4BothOrdOff.sgp) | オフ | 対象の4だけを1回 | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/S0-target-only4.mid) | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/S0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/S0-full-again.mid) |
| [S1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/S1/PatternExtra/G4BothOrdOff.sgp) | オン | 対象の4だけを1回 | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/S1-target-only4.mid) | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/S1-full-first.mid) | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/S1-full-again.mid) |
| [R0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/R0/PatternExtra/G4BothOrdOff.sgp) | オフ | ルーラーとピアノロールの空き行 | — | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/R0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/R0-full-again.mid) |
| [R1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/R1/PatternExtra/G4BothOrdOff.sgp) | オン | ルーラーとピアノロールの空き行 | — | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/R1-full-first.mid) | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/R1-full-again.mid) |
| [C0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/C0/PatternExtra/G4BothOrdOff.sgp) | オフ | 対象の Variation Choices を開閉 | — | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/C0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/C0-full-again.mid) |
| [C1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/C1/PatternExtra/G4BothOrdOff.sgp) | オン | 対象の Variation Choices を開閉 | — | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/C1-full-first.mid) | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/C1-full-again.mid) |
| [L0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/L0/PatternExtra/G4BothOrdOff.sgp) | オフ | 対象のルーラーだけ | — | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/L0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/L0-full-again.mid) |
| [L1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/L1/PatternExtra/G4BothOrdOff.sgp) | オン | 対象のルーラーだけ | — | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/L1-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/L1-full-again.mid) |
| [H0](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/H0/PatternExtra/G4BothOrdOff.sgp) | オフ | 対象の Part 見出しだけ | — | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/H0-full-first.mid) | [4](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/H0-full-again.mid) |
| [H1](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/inputs/H1/PatternExtra/G4BothOrdOff.sgp) | オン | 対象の Part 見出しだけ | — | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/H1-full-first.mid) | [2](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/midi/H1-full-again.mid) |

**対象を開くだけの D と、別 Segment を開く O・1回試聴する P・4回試聴する W は、対象でいずれも 4→4。** W で切り替える前の結果は Reset の両条件で 4→4→4→2。ルーラーだけで位置を指定する L でも、対象は両条件とも 4→4 だった。最後に押した位置はグリッドに揃い、表示上の Offset は0.450秒だった。

**対象の Variation ボタンを切り替える T・S、ピアノロールの空き行を押す R、Variation Choices を開閉する C、Part 見出しを押す H は、対象の最初がいずれも2。** 再試聴は Reset オフで4、オンで2だった。S で単独試聴したときは4が出た。再生を挟まない T でも、全表示へ戻した後の結果は S と同じだった。

R では画面に4つを表示したまま、ピアノロールの空き行で0.675秒から0.501秒の位置を指定できた。H では Part 見出しを押すとピアノロールの行の背景が淡黄色になり、Offset は0秒、Variation ボタンは4つとも押下表示のまま。対象を直接開く D に対し、この操作だけを加えると最初が4から2に変わった。

C では前回の録音前と同じ開閉を、別の Segment の先行試聴なしで行った。Reset オフの **2→4** とオンの **2→2** が再現した。今回の52本は、以前の2資料で採った同じ音高の MIDI と全バイトで一致した。対象・先行側とも1 Part、PChannel 11、6小節、同じコード設定での結果。

## 対象を切り替えたときと単独表示の画面

Project Tree のファイル行をダブルクリックすると、前面の Segment と Transport の対象が切り替わる。上段の Variation 番号では、単独表示中と、1〜4を戻した後の押下表示をそれぞれ確認した。S1 で4をダブルクリックした直後の Offset は0.675秒、全表示に戻した最後は0.501秒だった。再生の早い時点と中ほどの2画像で赤い番号を読み、MIDI の Variation と照合した。自然終了は Transport の緑のボタンで確認した。 [番号ボタンの表示マスク](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/displayed-masks.json)

![D0。対象の全表示の初回。赤い番号4](figures/var-prec-08-d0-full-first-early-0.jpg)

![D0。対象の全表示の再試聴。赤い番号4](figures/var-prec-09-d0-full-again-early-0.jpg)

![D1。対象の全表示の初回。赤い番号4](figures/var-prec-10-d1-full-first-early-0.jpg)

![D1。対象の全表示の再試聴。赤い番号4](figures/var-prec-11-d1-full-again-early-0.jpg)

![O0。先行側 G4OnlyOrdOff が前面](figures/var-prec-12-o0-prior-editor-0.jpg)

![O0。対象の全表示の初回。赤い番号4](figures/var-prec-13-o0-full-first-early-0.jpg)

![O0。対象の全表示の再試聴。赤い番号4](figures/var-prec-14-o0-full-again-early-0.jpg)

![O1。先行側 G4OnlyOrdOff が前面](figures/var-prec-15-o1-prior-editor-0.jpg)

![O1。対象の全表示の初回。赤い番号4](figures/var-prec-16-o1-full-first-early-0.jpg)

![O1。対象の全表示の再試聴。赤い番号4](figures/var-prec-17-o1-full-again-early-0.jpg)

![P0。先行側 G4OnlyOrdOff が前面](figures/var-prec-18-p0-prior-editor-0.jpg)

![P0。先行 Segment の初回。赤い番号4](figures/var-prec-19-p0-prior-first-early-0.jpg)

![P0。対象の全表示の初回。赤い番号4](figures/var-prec-20-p0-full-first-early-0.jpg)

![P0。対象の全表示の再試聴。赤い番号4](figures/var-prec-21-p0-full-again-early-0.jpg)

![P1。先行側 G4OnlyOrdOff が前面](figures/var-prec-22-p1-prior-editor-0.jpg)

![P1。先行 Segment の初回。赤い番号4](figures/var-prec-23-p1-prior-first-early-0.jpg)

![P1。対象の全表示の初回。赤い番号4](figures/var-prec-24-p1-full-first-early-0.jpg)

![P1。対象の全表示の再試聴。赤い番号4](figures/var-prec-25-p1-full-again-early-0.jpg)

![W0。先行側 G4OnlyOrdOff が前面](figures/var-prec-26-w0-prior-editor-0.jpg)

![W0。先行 Segment の初回。赤い番号4](figures/var-prec-27-w0-prior-first-early-0.jpg)

![W0。先行 Segment の再試聴。赤い番号4](figures/var-prec-28-w0-prior-again-early-0.jpg)

![W0。先行 Segment の4だけを表示](figures/var-prec-29-w0-prior-isolate4-0.jpg)

![W0。先行 Segment の4だけ。赤い番号4](figures/var-prec-30-w0-prior-only4-early-0.jpg)

![W0。1〜3を押して4つを表示](figures/var-prec-31-w0-prior-restore15-0.jpg)

![W0。先行 Segment の全表示復帰後。赤い番号2](figures/var-prec-32-w0-prior-restored-early-0.jpg)

![W0。対象の全表示の初回。赤い番号4](figures/var-prec-33-w0-full-first-early-0.jpg)

![W0。対象の全表示の再試聴。赤い番号4](figures/var-prec-34-w0-full-again-early-0.jpg)

![W1。先行側 G4OnlyOrdOff が前面](figures/var-prec-35-w1-prior-editor-0.jpg)

![W1。先行 Segment の初回。赤い番号4](figures/var-prec-36-w1-prior-first-early-0.jpg)

![W1。先行 Segment の再試聴。赤い番号4](figures/var-prec-37-w1-prior-again-early-0.jpg)

![W1。先行 Segment の4だけを表示](figures/var-prec-38-w1-prior-isolate4-0.jpg)

![W1。先行 Segment の4だけ。赤い番号4](figures/var-prec-39-w1-prior-only4-early-0.jpg)

![W1。1〜3を押して4つを表示](figures/var-prec-40-w1-prior-restore15-0.jpg)

![W1。先行 Segment の全表示復帰後。赤い番号2](figures/var-prec-41-w1-prior-restored-early-0.jpg)

![W1。対象の全表示の初回。赤い番号4](figures/var-prec-42-w1-full-first-early-0.jpg)

![W1。対象の全表示の再試聴。赤い番号4](figures/var-prec-43-w1-full-again-early-0.jpg)

![T0。4をダブルクリックした単独表示](figures/var-prec-44-t0-target-isolate4-0.jpg)

![T0。1〜3を押して4つを表示](figures/var-prec-45-t0-target-restore15-0.jpg)

![T0。対象の全表示の初回。赤い番号2](figures/var-prec-46-t0-full-first-early-0.jpg)

![T0。対象の全表示の再試聴。赤い番号4](figures/var-prec-47-t0-full-again-early-0.jpg)

![T1。4をダブルクリックした単独表示](figures/var-prec-48-t1-target-isolate4-0.jpg)

![T1。1〜3を押して4つを表示](figures/var-prec-49-t1-target-restore15-0.jpg)

![T1。対象の全表示の初回。赤い番号2](figures/var-prec-50-t1-full-first-early-0.jpg)

![T1。対象の全表示の再試聴。赤い番号2](figures/var-prec-51-t1-full-again-early-0.jpg)

![S0。4をダブルクリックした単独表示](figures/var-prec-52-s0-target-isolate4-0.jpg)

![S0。対象の4だけ。赤い番号4](figures/var-prec-53-s0-target-only4-early-0.jpg)

![S0。1〜3を押して4つを表示](figures/var-prec-54-s0-target-restore15-0.jpg)

![S0。対象の全表示の初回。赤い番号2](figures/var-prec-55-s0-full-first-early-0.jpg)

![S0。対象の全表示の再試聴。赤い番号4](figures/var-prec-56-s0-full-again-early-0.jpg)

![S1。4をダブルクリックした単独表示](figures/var-prec-57-s1-target-isolate4-0.jpg)

![S1。対象の4だけ。赤い番号4](figures/var-prec-58-s1-target-only4-early-0.jpg)

![S1。1〜3を押して4つを表示](figures/var-prec-59-s1-target-restore15-0.jpg)

![S1。対象の全表示の初回。赤い番号2](figures/var-prec-60-s1-full-first-early-0.jpg)

![S1。対象の全表示の再試聴。赤い番号2](figures/var-prec-61-s1-full-again-early-0.jpg)

![R0。番号4と同じ横位置の空き行をクリック](figures/var-prec-62-r0-roll-first-0.jpg)

![R0。3の横位置で止め、4つを表示したまま](figures/var-prec-63-r0-roll-last-0.jpg)

![R0。対象の全表示の初回。赤い番号2](figures/var-prec-64-r0-full-first-early-0.jpg)

![R0。対象の全表示の再試聴。赤い番号4](figures/var-prec-65-r0-full-again-early-0.jpg)

![R1。番号4と同じ横位置の空き行をクリック](figures/var-prec-66-r1-roll-first-0.jpg)

![R1。3の横位置で止め、4つを表示したまま](figures/var-prec-67-r1-roll-last-0.jpg)

![R1。対象の全表示の初回。赤い番号2](figures/var-prec-68-r1-full-first-early-0.jpg)

![R1。対象の全表示の再試聴。赤い番号2](figures/var-prec-69-r1-full-again-early-0.jpg)

![C0。試聴前に Variation Choices を開く](figures/var-prec-70-c0-choices-opened-0.jpg)

![C0。子ウィンドウを閉じて Segment に戻る](figures/var-prec-71-c0-choices-closed-0.jpg)

![C0。対象の全表示の初回。赤い番号2](figures/var-prec-72-c0-full-first-early-0.jpg)

![C0。対象の全表示の再試聴。赤い番号4](figures/var-prec-73-c0-full-again-early-0.jpg)

![C1。試聴前に Variation Choices を開く](figures/var-prec-74-c1-choices-opened-0.jpg)

![C1。子ウィンドウを閉じて Segment に戻る](figures/var-prec-75-c1-choices-closed-0.jpg)

![C1。対象の全表示の初回。赤い番号2](figures/var-prec-76-c1-full-first-early-0.jpg)

![C1。対象の全表示の再試聴。赤い番号2](figures/var-prec-77-c1-full-again-early-0.jpg)

![L0。ルーラーで最初の位置を指定](figures/var-prec-78-l0-position-first-0.jpg)

![L0。ルーラーのフォーカスを維持](figures/var-prec-79-l0-position-last-0.jpg)

![L0。対象の全表示の初回。赤い番号4](figures/var-prec-80-l0-full-first-early-0.jpg)

![L0。対象の全表示の再試聴。赤い番号4](figures/var-prec-81-l0-full-again-early-0.jpg)

![L1。ルーラーで最初の位置を指定](figures/var-prec-82-l1-position-first-0.jpg)

![L1。ルーラーのフォーカスを維持](figures/var-prec-83-l1-position-last-0.jpg)

![L1。対象の全表示の初回。赤い番号4](figures/var-prec-84-l1-full-first-early-0.jpg)

![L1。対象の全表示の再試聴。赤い番号4](figures/var-prec-85-l1-full-again-early-0.jpg)

![H0。対象を開いて見出しを押す前](figures/var-prec-86-h0-target-editor-0.jpg)

![H0。Part 見出しを押すと行が淡黄色](figures/var-prec-87-h0-part-header-focused-0.jpg)

![H0。対象の全表示の初回。赤い番号2](figures/var-prec-88-h0-full-first-early-0.jpg)

![H0。対象の全表示の再試聴。赤い番号4](figures/var-prec-89-h0-full-again-early-0.jpg)

![H1。対象を開いて見出しを押す前](figures/var-prec-90-h1-target-editor-0.jpg)

![H1。Part 見出しを押すと行が淡黄色](figures/var-prec-91-h1-part-header-focused-0.jpg)

![H1。対象の全表示の初回。赤い番号2](figures/var-prec-92-h1-full-first-early-0.jpg)

![H1。対象の全表示の再試聴。赤い番号2](figures/var-prec-93-h1-full-again-early-0.jpg)

## 終了時の状態

MIDI の書き出し用ツールバーを隠し、試験用コピーを通常終了した。開始時の原版コピーを1件開き直し、Project を閉じた状態、x50%、View の調査用4項目を確認した。元のウィンドウ位置と最大化に戻した。 [開始時のプロセス](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/captures/00-original-processes.json) · [終了時のプロセス](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/captures/99-original-processes.json) · [終了時のウィンドウ](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/captures/final-windows.json)

掲載画面 94 枚、MIDI 52 本。 [赤い番号と Reset の画像照合](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/frames.json) · [掲載画像の対応](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/published-figures.json) · [照合結果](../../../work/original-gui/SEG-14-variation-order-prior-audition/20261115T164229955568Z/audit.json)

![原版コピーを開き直した後の View。調査用の4項目](figures/var-prec-94-97-final-view-1.jpg)
