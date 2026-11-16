# SEG-14　外部 Style の V 単独と IV＋V

[調査計画](README.md) · [内蔵 Pattern の条件比較](seg-14-variation-condition-order.md) · [固定 C・G と C→G の外部 Style](seg-14-variation-style-reference.md) · [入力と保存値](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/seed-off-fixture.json) · [全 MIDI イベント](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/measurements.json)

2026-11-16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900。スクリーンキーボードより下に置いた1166×352 pxのウィンドウで採取した。太い矢印と青い光は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。試聴を採取するときだけ Wave/MIDI Export Toolbar を加え、Tempo Modifier を x100% にそろえた。

## 8組の比較素材

G メジャーを最初の小節に置く。Segment は1/4、6小節、100 BPM、ループ指定なし。各組で、同じ原版用 Project に同名・同じ識別子の Segment と同じ Style1.stp を置いた。内蔵版は元の Pattern Track を保持し、外部版はその1トラックを第1小節先頭の **Style1** の参照に置き換えた。Tempo、TimeSig、Chords、Bands とファイル識別子は各組で全バイト一致した。

どちらも1 Part、PChannel 11、Lock ID None。5行目以降は無効。Variation 1〜4の Functions は **I、I、i、V** または **I、I、i、IV＋V**。Root、Type、Dest は全選択。4個の音高はキー60、64、67、72で区別する。12件の元ノートの長さは280 tick、Velocity 88。Play の **in random order** と **in order from first**、Reset Variation Order on Play のオン・オフを組み合わせた。

外部 Style には以前の試験で使った Style1・Pattern1 の構造を使った。元の Part のノート・条件・表示マスク・Play を移し、Pattern ヘッダーの Reset も合わせた。Style 固有のリズムマップは各小節の先頭1拍、Pattern1 を単独で開いたときの編集画面のコードは C メジャー。参照する Segment のコードは全試行で G メジャー。8組の外部版は Seed Variations をオフにした。初期素材の外部参照は Seed 有効・値0で、4条件ではこの状態でも別起動して比較した。外部版同士の保存値は Enable の1バイトだけが異なる。 [Seed オフの素材作成](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/prepare_external_seed_off.py) [素材生成と検証](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/prepare_external_functions.py)

![原版コピーを別起動した直後](figures/var-exfx-01-rov-x-launch-idle-0.jpg)

![外部版。Chords は G メジャー、Styles は Style1](figures/var-exfx-02-rov-x-target-editor-0.jpg)

![内蔵版。Variation 1〜4の番号が見える](figures/var-exfx-03-rov-i-target-editor-0.jpg)

![View で書き出しのツールバーを追加](figures/var-exfx-04-rov-x-target-export-view-1.jpg)

![対象名と出力先を確認して待機](figures/var-exfx-05-rov-x-full-first-armed-0.jpg)

![外部 Style の先頭再生。Styles 行を赤い位置線が通過](figures/var-exfx-06-rov-x-full-first-early-0.jpg)

![再生中。位置線が右へ進む](figures/var-exfx-07-rov-x-full-first-late-0.jpg)

![自然終了。緑の再生ボタンと Offset 0秒](figures/var-exfx-08-rov-x-full-first-end-0.jpg)

## Segment を開き、先頭から2回試聴する

1. Producer 0件を確認し、調査用コピーを1件起動する。各組は外部版からと内蔵版からの順を交互にした。
2. Project を開き、ツリーから対象 Segment エディターを開く。外部版では **Styles** 行に Style1、内蔵版では Pattern Part と Variation 番号が表示される。エディターを開いた時点の選択・表示のまま、最初の2回を採る。
3. MIDI 側の **…** で出力先を指定し、右の書き出しボタンを待機にする。Transport の対象名を読み、**Play From Start** を押して自然終了を待つ。表示を保ったまま再試聴を採る。
4. 内蔵版では再試聴の後で Part と Pattern のプロパティを撮る。試験用 Project を閉じ、アプリを終了する。閉鎖時に Producer が .pro の参照とエディターの状態を書き出した。試行後も Segment と Style のファイルは凍結版と全バイト一致した。

表の数字は初回と再試聴の Variation 番号。1回の試聴中で3音の番号が異なる場合は括弧に収めて表示する。各数字のリンク先は書き出した MIDI。

| 行4の Functions | Play | Reset | 内蔵 Pattern の2回 | 外部 Style・Seed オフの2回 |
| --- | --- | --- | --- | --- |
| V | in random order | オフ | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROV-I-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROV-I-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROV-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROV-X0-full-again.mid) |
| IV＋V | in random order | オフ | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROB-I-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROB-I-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROB-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROB-X0-full-again.mid) |
| V | in random order | オン | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCV-I-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCV-I-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCV-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCV-X0-full-again.mid) |
| IV＋V | in random order | オン | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCB-I-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCB-I-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCB-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCB-X0-full-again.mid) |
| V | in order from first | オフ | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOV-I-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOV-I-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOV-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOV-X0-full-again.mid) |
| IV＋V | in order from first | オフ | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOB-I-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOB-I-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOB-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOB-X0-full-again.mid) |
| V | in order from first | オン | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCV-I-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCV-I-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCV-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCV-X0-full-again.mid) |
| IV＋V | in order from first | オン | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCB-I-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCB-I-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCB-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCB-X0-full-again.mid) |

外部版では再生中に赤い位置線が Styles 行を横切る。先頭再生を押した場所にポインターを置いたままにすると、緑の三角が停止ボタンに変わり、ツールチップは **Stop Immediate** に切り替わった。自然終了時は緑の再生ボタンと Offset 0秒に戻り、書き出し欄のファイル名は空になった。内蔵版では位置線に加え、再生中の Variation 番号が赤くなる。

**8組とも内蔵 Pattern と Seed オフの外部 Style で 4→4。** 初回と再試聴の各3音はすべてキー72。Note On は384・1920・3456 tick、長さ280 tick、Velocity 88、チャンネル11で一致した。

初回と再試聴を組ごとに比べた16組の MIDI は、第2トラックの名前が内蔵版で `11`、外部版で `Pattern`。トラック名のイベントを外し、チャンク長を合わせると全16組でバイトが一致した。テンポ、拍子、Control Change、Program Change、Note On・Off を計測値でも照合した。

対象のエディターを開いた直後の選択状態から **Play From Start** を2回押した結果。以前の内蔵 Pattern では、順番再生の IV＋V で Variation Choices を開閉してから試聴すると、Reset オフが **2→4**、オンが **2→2** だった。 [内蔵版で事前操作を変えた比較](seg-14-variation-order-prior-audition.md)

### 保存時の Seed 有効・値0と比較

| 行4 | Play | Reset | Seed 有効・値0 | Seed オフ |
| --- | --- | --- | --- | --- |
| V | in order from first | オン | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCV-X-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCV-X-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCV-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OCV-X0-full-again.mid) |
| IV＋V | in order from first | オフ | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOB-X-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOB-X-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOB-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/OOB-X0-full-again.mid) |
| IV＋V | in random order | オン | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCB-X-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCB-X-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCB-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/RCB-X0-full-again.mid) |
| V | in random order | オフ | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROV-X-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROV-X-full-again.mid) | [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROV-X0-full-first.mid) → [4](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/midi/ROV-X0-full-again.mid) |

保存時の Seed 有効・値0の外部版は、4条件の初回と再試聴でいずれも **4→4**。対応する Seed オフの外部版と比べると、8組の MIDI が全バイト一致した。今回の比較では、保存した値0を読み込んだ状態から2回再生した。

### G4Only の内蔵版

V、in random order、Reset オフ。

![G4Only の内蔵版。初回、MIDI の Variation 4・4・4](figures/var-exfx-09-rov-i-full-first-early-0.jpg)

![G4Only の内蔵版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-10-rov-i-full-again-early-0.jpg)

### G4Only の外部版

V、in random order、Reset オフ。

![G4Only の外部版。初回、MIDI の Variation 4・4・4](figures/var-exfx-11-rov-x0-full-first-early-0.jpg)

![G4Only の外部版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-12-rov-x0-full-again-early-0.jpg)

### G4Both の内蔵版

IV+V、in random order、Reset オフ。

![G4Both の内蔵版。初回、MIDI の Variation 4・4・4](figures/var-exfx-13-rob-i-full-first-early-0.jpg)

![G4Both の内蔵版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-14-rob-i-full-again-early-0.jpg)

### G4Both の外部版

IV+V、in random order、Reset オフ。

![G4Both の外部版。初回、MIDI の Variation 4・4・4](figures/var-exfx-15-rob-x0-full-first-early-0.jpg)

![G4Both の外部版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-16-rob-x0-full-again-late-0.jpg)

### G4OnlyReset の内蔵版

V、in random order、Reset オン。

![G4OnlyReset の内蔵版。初回、MIDI の Variation 4・4・4](figures/var-exfx-17-rcv-i-full-first-early-0.jpg)

![G4OnlyReset の内蔵版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-18-rcv-i-full-again-early-0.jpg)

### G4OnlyReset の外部版

V、in random order、Reset オン。

![G4OnlyReset の外部版。初回、MIDI の Variation 4・4・4](figures/var-exfx-19-rcv-x0-full-first-early-0.jpg)

![G4OnlyReset の外部版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-20-rcv-x0-full-again-early-0.jpg)

### G4BothReset の内蔵版

IV+V、in random order、Reset オン。

![G4BothReset の内蔵版。初回、MIDI の Variation 4・4・4](figures/var-exfx-21-rcb-i-full-first-early-0.jpg)

![G4BothReset の内蔵版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-22-rcb-i-full-again-early-0.jpg)

### G4BothReset の外部版

IV+V、in random order、Reset オン。

![G4BothReset の外部版。初回、MIDI の Variation 4・4・4](figures/var-exfx-23-rcb-x0-full-first-early-0.jpg)

![G4BothReset の外部版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-24-rcb-x0-full-again-early-0.jpg)

### G4OnlyOrdOff の内蔵版

V、in order from first、Reset オフ。

![G4OnlyOrdOff の内蔵版。初回、MIDI の Variation 4・4・4](figures/var-exfx-25-oov-i-full-first-early-0.jpg)

![G4OnlyOrdOff の内蔵版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-26-oov-i-full-again-early-0.jpg)

### G4OnlyOrdOff の外部版

V、in order from first、Reset オフ。

![G4OnlyOrdOff の外部版。初回、MIDI の Variation 4・4・4](figures/var-exfx-27-oov-x0-full-first-early-0.jpg)

![G4OnlyOrdOff の外部版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-28-oov-x0-full-again-early-0.jpg)

### G4BothOrdOff の内蔵版

IV+V、in order from first、Reset オフ。

![G4BothOrdOff の内蔵版。初回、MIDI の Variation 4・4・4](figures/var-exfx-29-oob-i-full-first-early-0.jpg)

![G4BothOrdOff の内蔵版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-30-oob-i-full-again-early-0.jpg)

### G4BothOrdOff の外部版

IV+V、in order from first、Reset オフ。

![G4BothOrdOff の外部版。初回、MIDI の Variation 4・4・4](figures/var-exfx-31-oob-x0-full-first-early-0.jpg)

![G4BothOrdOff の外部版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-32-oob-x0-full-again-early-0.jpg)

### G4OnlyOrdOn の内蔵版

V、in order from first、Reset オン。

![G4OnlyOrdOn の内蔵版。初回、MIDI の Variation 4・4・4](figures/var-exfx-33-ocv-i-full-first-early-0.jpg)

![G4OnlyOrdOn の内蔵版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-34-ocv-i-full-again-early-0.jpg)

### G4OnlyOrdOn の外部版

V、in order from first、Reset オン。

![G4OnlyOrdOn の外部版。初回、MIDI の Variation 4・4・4](figures/var-exfx-35-ocv-x0-full-first-early-0.jpg)

![G4OnlyOrdOn の外部版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-36-ocv-x0-full-again-early-0.jpg)

### G4BothOrdOn の内蔵版

IV+V、in order from first、Reset オン。

![G4BothOrdOn の内蔵版。初回、MIDI の Variation 4・4・4](figures/var-exfx-37-ocb-i-full-first-early-0.jpg)

![G4BothOrdOn の内蔵版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-38-ocb-i-full-again-early-0.jpg)

### G4BothOrdOn の外部版

IV+V、in order from first、Reset オン。

![G4BothOrdOn の外部版。初回、MIDI の Variation 4・4・4](figures/var-exfx-39-ocb-x0-full-first-early-0.jpg)

![G4BothOrdOn の外部版。再試聴、MIDI の Variation 4・4・4](figures/var-exfx-40-ocb-x0-full-again-early-0.jpg)

![順番再生の内蔵版。Part の Play と Lock ID](figures/var-exfx-41-oob-i-part-tab-1.jpg)

![内蔵版の Reset オフ](figures/var-exfx-42-oob-i-pattern-tab-1.jpg)

![内蔵版の Reset オン](figures/var-exfx-43-ocb-i-pattern-tab-1.jpg)

## 参照イベントから Style の編集画面へ

Segment の **Styles** 行にある Style1 のセルを選んで **F11** を押すと、**Style Properties** に参照先 **PatternExtra: Style1 1/4** と **Measure 1** が出た。再生用の Seed を見たい場合は、セルの左にある **Styles 見出し**を選んで F11 を押す。こちらは **Style Track Properties** で、**Seed Variations** タブがある。

ツリーで **Style1.stp > Style1 > Patterns > Pattern1** を開くと、前面は **Pattern: Style1 - Pattern1** に、Transport は **Style1.stp: Pattern1** に変わった。ピアノロールの Part 見出しを選んで F11 を押すと **Pattern Part Properties** が開く。上段の音符と疑問符を押すと **Variation Choices** が開き、V 単独と IV＋V で行4の黒字が変わる。ツリーの Pattern1 自体を選んで F11 を押すと **Pattern** ページに名称、長さ、Groove Range、Embellishment、Chord Rhythm が出た。Reset の条件は各素材の保存ヘッダーで照合した。

Segment へ戻るには、ツリーで **.sgp ファイル行の下にある Segment の論理行**を開く。前面と Transport が Segment に戻り、Styles 行が再表示された。開いたままの .sgp ファイル行をダブルクリックした回は、ツリーが折りたたまれ、前面は Pattern1 のままだった。

![Segment の Styles 行。Style1 を第1小節で参照](figures/var-exfx-44-rov-x-reference-properties-1.jpg)

![Style1、Patterns、Pattern1 の順に展開](figures/var-exfx-45-rov-x-pattern1-tree-0.jpg)

![Pattern1 を開く。Transport も Style1.stp: Pattern1](figures/var-exfx-46-rov-x-style-pattern-0.jpg)

![パート見出しの Properties。Play と PChannel 11](figures/var-exfx-47-rov-x-style-props-1.jpg)

![Style の Variation Choices。行4の V だけが黒字](figures/var-exfx-48-rov-x-style-choices-0.jpg)

![Tree の Pattern1 の Properties。6小節、Groove Range 1〜100](figures/var-exfx-49-rov-x-style-pattern-props-1.jpg)

![ツリーの Segment の論理行から Segment に戻る](figures/var-exfx-50-rov-x-return-segment-0.jpg)

![Styles 見出しの F11。Seed オフ、2つの操作ボタンは灰色](figures/var-exfx-51-ocb-x0-seed-disabled-1.jpg)

![IV＋V の Pattern1。ツリー、前面、Transport の状態](figures/var-exfx-52-ocb-x0-style-pattern-0.jpg)

![外部版の Part。in order from first、Lock ID は None](figures/var-exfx-53-ocb-x0-style-props-1.jpg)

![IV＋V の Variation Choices。行4の IV と V が黒字](figures/var-exfx-54-ocb-x0-style-choices-0.jpg)

## 終了時の状態

書き出し用のツールバーを隠して試験用コピーを終了した。開始時の原版コピー1件を開き直し、Project を閉じた状態、x50%、調査用の View 4項目を確認した。元のウィンドウ位置と最大化に戻した。 [開始時のプロセス](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/captures/00-original-processes.json) · [終了時のプロセス](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/captures/99-original-processes.json) · [終了時のウィンドウ](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/captures/final-windows.json)

掲載画面 55 枚、MIDI 40 本。 [画面と MIDI の検証](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/audit.json) · [撮影フレームの計測](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/frames.json) · [掲載画像の一覧](../../../work/original-gui/SEG-14-variation-external-functions/20261115T173315424Z/published-figures.json)

![調査用4項目に戻した View メニュー](figures/var-exfx-55-97-final-view-1.jpg)
