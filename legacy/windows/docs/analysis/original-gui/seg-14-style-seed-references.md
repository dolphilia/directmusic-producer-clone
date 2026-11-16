# SEG-14　Seed Variations と複数 Style・有限ループ

[調査計画](README.md) · [手入力と再適用](seg-14-style-seed-bounds.md) · [内蔵 Pattern の有限ループ](seg-14-variation-play-modes.md) · [素材と起動条件](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/fixture.json) · [MIDI の全イベント](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/measurements.json)

2026-11-16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900。全景はスクリーンキーボードの下で **1166×352 px**。太い矢印と青い光は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。書き出しを採る間に Wave/MIDI Export Toolbar を追加し、Tempo Modifier を x100% に設定した。

## 入力と操作

前回保存した Seed 1、Enable オンの **Segment2** を出発点とした。コードは先頭の **2CM**。4/4、240 BPM、PChannel 1、Pattern1 の長さは1小節、Play は **in random order**、Lock ID は None。4つの Variation はキー48・60・72・84。1小節は3072 tick、発音位置は第1拍と第3拍。Style2 は Style1 のコピーから Style・Part・内蔵 Band の識別子を分け、ノートの Velocity を100から72に変更した。MIDI では Velocity 100を Style1、72を Style2 として読む。 [素材生成](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/prepare_style_references.py) · [18小節の対照の生成](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/extend_linear_control.py)

| 試験用 Segment2 | 小節数 | Repeat |
| --- | ---: | ---: |
| [Style1のみ](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/inputs/A-single/Project2/Segment2.sgp) | 8 | 0 |
| [Style2のみ](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/inputs/B-single/Project2/Segment2.sgp) | 8 | 0 |
| [Style1 → Style2 → Style1](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/inputs/C-switch/Project2/Segment2.sgp) | 8 | 0 |
| [Style1のみ・有限ループ](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/inputs/D-loop-single/Project2/Segment2.sgp) | 8 | 2 |
| [参照切替・有限ループ](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/inputs/E-loop-switch/Project2/Segment2.sgp) | 8 | 2 |
| [Style1のみ・直線18小節](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/inputs/F-linear/Project2/Segment2.sgp) | 18 | 0 |

Styles の**見出し**を選び **F11 > Seed Variations** を開く。Enable を一度オフ、オンにして、Edit Seed に表示された1を確認した。777の試行では **Edit Seed...** に値を入れて **OK**。Styles の**セル**を選んで F11 を押したときは、参照先と小節が出る **Style Properties** が開いた。各試行は Transport の対象が Segment2 であることを確認し、**Play From Start** から自然終了までの MIDI を採った。

![Segment2。Styles の第1・第4・第7小節と、ツリーの2つの Style](figures/seed-ref-01-c-switch-active-segment-0.jpg)

![Seed Variations をオフにした状態](figures/seed-ref-02-c-audition-off-seed-setting-1.jpg)

![Enable を戻したあとの Seed 1](figures/seed-ref-03-c-audition-on-read-seed-value-before-2.jpg)

![Seed を777に変更する直前](figures/seed-ref-04-c-change-777-entered-2.jpg)

![Styles セルの Properties。第1小節はStyle1](figures/seed-ref-05-c-bar1-reference-1.jpg)

![Styles セルの Properties。第4小節はStyle2](figures/seed-ref-06-c-bar4-reference-1.jpg)

![Styles セルの Properties。第7小節はStyle1](figures/seed-ref-07-c-bar7-reference-1.jpg)

## 参照先の切り替え

参照を切り替える8小節の Segment は、**第1小節 Style1、第4小節 Style2、第7小節 Style1**。下表の参照欄は Style 名の末尾、Variation 欄は各小節の出力番号。各列は再生の順に並ぶ。

| 参照条件 | 操作 | 参照先（再生順） | Variation（再生順） |
| --- | --- | --- | --- |
| Style1のみ | Seed 1 | 1・1・1・1・1・1・1・1 | [3・4・4・2・3・2・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/A-single-seed1.mid) |
| Style1のみ | Seed 777 | 1・1・1・1・1・1・1・1 | [1・3・1・3・4・1・4・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/A-single-seed777.mid) |
| Style2のみ | Seed 1 | 2・2・2・2・2・2・2・2 | [3・4・4・2・3・2・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/B-single-seed1.mid) |
| Style2のみ | Seed 777 | 2・2・2・2・2・2・2・2 | [1・3・1・3・4・1・4・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/B-single-seed777.mid) |
| Style1 → Style2 → Style1 | Enable オフ、初回 | 1・1・1・2・2・2・1・1 | [4・4・4・1・1・4・3・1](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/C-switch-off-first.mid) |
| Style1 → Style2 → Style1 | Enable オフ、再試聴 | 1・1・1・2・2・2・1・1 | [2・1・3・3・4・2・3・2](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/C-switch-off-again.mid) |
| Style1 → Style2 → Style1 | Seed 1 | 1・1・1・2・2・2・1・1 | [3・4・4・2・3・2・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/C-switch-seed1.mid) |
| Style1 → Style2 → Style1 | Seed 1、再試聴 | 1・1・1・2・2・2・1・1 | [3・4・4・2・3・2・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/C-switch-seed1-again.mid) |
| Style1 → Style2 → Style1 | Seed 777 | 1・1・1・2・2・2・1・1 | [1・3・1・3・4・1・4・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/C-switch-seed777.mid) |
| Style1 → Style2 → Style1 | Seed 777、再試聴 | 1・1・1・2・2・2・1・1 | [1・3・1・3・4・1・4・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/C-switch-seed777-again.mid) |
| Style1 → Style2 → Style1 | Style2 の位置で Seed 1 を確定 | 1・1・1・2・2・2・1・1 | [3・4・4・2・3・2・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/C-switch-seed1-at-style2.mid) |
| Style1 → Style2 → Style1 | 同じ設定で再試聴 | 1・1・1・2・2・2・1・1 | [3・4・4・2・3・2・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/C-switch-seed1-at-style2-again.mid) |

**Seed 1 と777は、それぞれ Style1 のみ、Style2 のみ、参照切替の3条件で、8小節の Variation 番号が一致した。** Enable オフで参照を切り替えた2回は、実際の参照順は同じで Variation の列が異なった。Enable を入れ直した Seed 1 と、変更した Seed 777 は、それぞれの参照切替の初回・再試聴で MIDI が全バイト一致した。

さらに第4小節の **Style2 のセル**を選び、Offset **3.239秒**で777から1に変更した。確定前後で Offset は3.239秒。Play From Start から採った2本の MIDI は、位置線が先頭にあった状態で Seed 1 を適用した2本と全バイト一致した。この操作後の原版保存でも、参照の3位置と Seed 1、Enable 1 を確認した。 [3件の参照と Seed 1 を保存した Segment](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/saved/C-style2-seed1.sgp)

![Style1のみ。Seed 1、第4小節付近](figures/seed-ref-08-a-single-seed1-after-switch-0.jpg)

![Style1のみ。Seed 777、第4小節付近](figures/seed-ref-09-a-single-seed777-after-switch-0.jpg)

![Style2のみ。Seed 1、第4小節付近](figures/seed-ref-10-b-single-seed1-after-switch-0.jpg)

![Style2のみ。Seed 777、第4小節付近](figures/seed-ref-11-b-single-seed777-after-switch-0.jpg)

![Style1 → Style2 → Style1。Enable オフ、初回、第4小節付近](figures/seed-ref-12-c-switch-off-first-after-switch-0.jpg)

![Style1 → Style2 → Style1。Enable オフ、再試聴、第4小節付近](figures/seed-ref-13-c-switch-off-again-after-switch-0.jpg)

![Style1 → Style2 → Style1。Seed 1、第4小節付近](figures/seed-ref-14-c-switch-seed1-after-switch-0.jpg)

![Style1 → Style2 → Style1。Seed 1、再試聴、第4小節付近](figures/seed-ref-15-c-switch-seed1-again-after-switch-0.jpg)

![Style1 → Style2 → Style1。Seed 777、第4小節付近](figures/seed-ref-16-c-switch-seed777-after-switch-0.jpg)

![Style1 → Style2 → Style1。Seed 777、再試聴、第4小節付近](figures/seed-ref-17-c-switch-seed777-again-after-switch-0.jpg)

![Style1 → Style2 → Style1。Style2 の位置で Seed 1 を確定、第4小節付近](figures/seed-ref-18-c-switch-seed1-at-style2-after-switch-0.jpg)

![Style1 → Style2 → Style1。同じ設定で再試聴、第4小節付近](figures/seed-ref-19-c-switch-seed1-at-style2-again-after-switch-0.jpg)

![Style2 へ切り替わる前の位置線](figures/seed-ref-20-c-switch-seed1-before-switch-0.jpg)

![Style1 に戻った後の位置線](figures/seed-ref-21-c-switch-seed1-after-return-0.jpg)

![Style2 の第4小節に置いた位置線](figures/seed-ref-22-c-position-style2-before-edit-0.jpg)

![同じ Offset で777から1へ変更](figures/seed-ref-23-c-style2-seed1-entered-2.jpg)

![確定後も Offset 3.239秒](figures/seed-ref-24-c-position-style2-after-edit-0.jpg)

## 有限ループと同じ長さの直線再生

ツリーの Segment2 の論理行から **F11 > Loop**。**Repeat 2、Start 2:1:1:0、End 7:1:1:0**。Style2 を参照する区間から第2小節へ折り返す。最初の6小節のあと、第2〜6小節を2回通り、第7・8小節へ進む。直線再生の対照は同じテンポの18小節、Repeat 0で Style1 のみ。いずれも書き出し上の経過は18小節分。

| 参照条件 | 操作 | 参照先（再生順） | Variation（再生順） |
| --- | --- | --- | --- |
| Style1のみ・有限ループ | Seed 1 | 1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1 | [3・4・4・2・3・2・2・4・2・4・1・2・4・4・4・4・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/D-loop-single-seed1.mid) |
| Style1のみ・有限ループ | Seed 1、再試聴 | 1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1 | [3・4・4・2・3・2・2・4・2・4・1・2・4・4・4・4・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/D-loop-single-seed1-again.mid) |
| 参照切替・有限ループ | Seed 1 | 1・1・1・2・2・2・1・1・2・2・2・1・1・2・2・2・1・1 | [3・4・4・2・3・2・2・4・2・4・1・2・4・4・4・4・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/E-loop-switch-seed1.mid) |
| 参照切替・有限ループ | Seed 1、再試聴 | 1・1・1・2・2・2・1・1・2・2・2・1・1・2・2・2・1・1 | [3・4・4・2・3・2・2・4・2・4・1・2・4・4・4・4・1・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/E-loop-switch-seed1-again.mid) |
| 参照切替・有限ループ | Seed 777 | 1・1・1・2・2・2・1・1・2・2・2・1・1・2・2・2・1・1 | [1・3・1・3・4・1・2・1・1・4・3・3・3・1・3・3・4・4](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/E-loop-switch-seed777.mid) |
| Style1のみ・直線18小節 | Seed 1 | 1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1 | [3・4・4・2・3・2・1・4・3・2・3・4・1・4・4・2・2・1](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/F-linear-seed1.mid) |
| Style1のみ・直線18小節 | Seed 777 | 1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1・1 | [1・3・1・3・4・1・4・4・3・4・2・4・3・1・4・1・1・1](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/midi/F-linear-seed777.mid) |

Seed 1 の最初の6小節は、両方の有限ループと18小節の直線再生で一致した。**最初の折り返し直後に当たる出力の第7小節**では、有限ループが Variation 2、直線再生が1。参照切替の有限ループで Seed 777 にすると、同じ箇所は2、対応する直線再生は4だった。

Seed 1 の有限ループで聞こえた18小節の Variation 番号は、Style1 のみと参照切替で一致した。参照切替では、2回とも Velocity 72の区間から Velocity 100へ戻った。ループ区間の2回の反復は、Seed 1 で **2・4・2・4・1** と **2・4・4・4・4**。第7・8小節へ進んだときの2音高は、Seed 1、777のそれぞれで8小節の直線再生の第7・8小節と一致した。

MIDI 書き出しの折り返しは **18432 tick（6秒）** と **33792 tick（11秒）**。いずれもテンポ250000 µs/拍のイベントが再度出力された。画面では、最初の折り返しの前後で Elapsed が5.496から6.311秒へ進み、Offset は **5.495から1.310秒**に戻った。2回目を折り返した後の画面は Elapsed 11.408秒、Offset 1.407秒。 [参照切替とループを保存した Segment](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/saved/E-loop-switch-native.sgp)

![Style1のみ・有限ループ。Repeat 2、始点2:1:1:0、終点7:1:1:0](figures/seed-ref-25-d-loop-single-loop-properties-1.jpg)

![Style1のみ・有限ループ。1回目の折り返し直前](figures/seed-ref-26-d-loop-single-seed1-before-wrap-0.jpg)

![Style1のみ・有限ループ。1回目の折り返し直後](figures/seed-ref-27-d-loop-single-seed1-after-wrap-0.jpg)

![Style1のみ・有限ループ。2回目の折り返し直前](figures/seed-ref-28-d-loop-single-seed1-before-second-0.jpg)

![Style1のみ・有限ループ。2回目の折り返し直後](figures/seed-ref-29-d-loop-single-seed1-after-second-0.jpg)

![Style1のみ・有限ループ。折り返しを終え、第7〜8小節へ](figures/seed-ref-30-d-loop-single-seed1-tail-0.jpg)

![Style1のみ・有限ループ。自然終了後](figures/seed-ref-31-d-loop-single-seed1-end-0.jpg)

![参照切替・有限ループ。Repeat 2、始点2:1:1:0、終点7:1:1:0](figures/seed-ref-32-e-loop-switch-loop-properties-1.jpg)

![参照切替・有限ループ。1回目の折り返し直前](figures/seed-ref-33-e-loop-switch-seed1-before-wrap-0.jpg)

![参照切替・有限ループ。1回目の折り返し直後](figures/seed-ref-34-e-loop-switch-seed1-after-wrap-0.jpg)

![参照切替・有限ループ。2回目の折り返し直前](figures/seed-ref-35-e-loop-switch-seed1-before-second-0.jpg)

![参照切替・有限ループ。2回目の折り返し直後](figures/seed-ref-36-e-loop-switch-seed1-after-second-0.jpg)

![参照切替・有限ループ。折り返しを終え、第7〜8小節へ](figures/seed-ref-37-e-loop-switch-seed1-tail-0.jpg)

![参照切替・有限ループ。自然終了後](figures/seed-ref-38-e-loop-switch-seed1-end-0.jpg)

![参照切替の有限ループで、Seed を777へ変更](figures/seed-ref-39-e-loop-switch-apply777-entered-2.jpg)

![Seed 777。Style1 の区間へ折り返した直後](figures/seed-ref-40-e-loop-switch-seed777-after-wrap-0.jpg)

![同じ実時間の対照。18小節、Style1のみ](figures/seed-ref-41-f-linear-active-segment-0.jpg)

![直線再生。最初の折り返し時刻の手前に対応](figures/seed-ref-42-f-linear-seed1-t5-0.jpg)

![直線再生。同時刻の通過後も右へ進む](figures/seed-ref-43-f-linear-seed1-t6-0.jpg)

## 終了時の状態

書き出しツールバーを隠し、試験用コピーを通常終了した。開始時の原版コピーを1件開き直し、Project を閉じた状態、x50%、調査用の View 4項目、元のウィンドウ位置と最大化に戻した。 [開始時のプロセス](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/captures/00-original-processes.json) · [終了時のプロセス](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/captures/99-original-processes.json) · [終了時のウィンドウ](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/captures/final-windows.json)

掲載画面 44 枚、MIDI 19 本。 [画像とハッシュの一覧](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/published-figures.json) · [撮影時の位置線と Transport](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/transport-frames.json) · [照合結果](../../../work/original-gui/SEG-14-style-seed-references/20261115T184101915Z/audit.json)

![終了時の View。調査用の4項目](figures/seed-ref-44-97-final-view-1.jpg)
