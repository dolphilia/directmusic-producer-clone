# SEG-14　内蔵 Pattern と外部 Style の Variation 選択

[調査計画](README.md) · [Functions・Root・Type・Dest の比較](seg-14-variation-chord-criteria.md) · [外部 Style のコード転回](seg-14-external-style-inversion.md) · [比較素材とハッシュ](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/fixture.json) · [全 MIDI イベント](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/measurements.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の作業用コピー。全景946×319 px。スクリーンキーボードと重なりを避けるため枠を復元して下方で採取した。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。MIDI を採る間だけ Wave/MIDI Export Toolbar を表示し、Tempo Modifier x100%。青い光と太い矢印は操作ツールの表示。

## 同じノートとコードを持つ3組

前回の Q1C、Q2G、Q6CtoG と、内蔵 Pattern Track を先頭の Style1 参照に置き換えた X1C、X2G、X6CtoG を、同じ PatternExtra Project で開いた。各組で Tempo、TimeSig、Chords、Bands のトラックは全バイト一致。外部 Style1 > Pattern1 の Part は内蔵側の12件のノートレコード、Variation Choices、PChannel 11、Play の **in random order**、表示マスクを引き継いだ。Part の識別子は Style 内の参照に合わせた。再生中に外部 Style の3文書が参照するファイルは、同じ `Style1.stp`。 [素材の作成](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/prepare_style_reference.py)

| コードの配置 | 内蔵 Pattern | 外部 Style1 |
| --- | --- | --- |
| 先頭から C メジャー | Q1C | X1C |
| 先頭から G メジャー | Q2G | X2G |
| 第1小節 C、第3小節 G | Q6CtoG | X6CtoG |

全組が6小節、1/4、100 BPM。Functions の行1〜4は **I・V・i・IV**、MIDI キーは順に **60・64・67・72**。Var Switch Point と Part の CC 曲線はない。3つの発音位置は384、1920、3456 tick、長さ280 tick、Velocity 88。拍子は調査用コピーの表示と MIDI の時刻で照合した。

![Project を開く前の調査用画面](figures/var-style-01-03-comparison-window-0.jpg)

![View で書き出しツールバーを表示](figures/var-style-02-05-export-view-1.jpg)

![3組を含む PatternExtra を選択](figures/var-style-03-06-open-matched-project-path-1.jpg)

![内蔵と外部参照の各 Segment、共通の Style1](figures/var-style-04-07-project-expanded-0.jpg)

![内蔵 Pattern の Q1C。PChannel 11](figures/var-style-05-08-internal-c-focused-0.jpg)

![内蔵 Pattern の Functions は I・V・i・IV](figures/var-style-06-09-internal-c-variation-choices-0.jpg)

![外部 Style 側の Variation Choices にも同じ4条件](figures/var-style-07-25-style-variation-choices-0.jpg)

## Segment エディターを前面にした先頭再生

Project Tree で対象 Segment を開き、Transport のリストで対象名を確認した。Wave/MIDI Export Toolbar の **…** で出力先を指定し、右のボタンで書き出しを待機。**Play From Start** を押して自然終了した。内蔵側の画面には赤い Variation 番号と位置線があり、外部側では Styles 行に **Style1**、Chords 行にコードが見える。下表の Variation は各 Note On のキーから読んだ。 [撮影フレームの計測](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/frames.json)

| 試聴 | Transport | 発音順の Variation | MIDI キー |
| --- | --- | --- | --- |
| 内蔵 C の初回 | Q1C | 3 → 3 → 3 | [67 → 67 → 67](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M01-internal-c.mid) |
| 外部 G の初回 | X2G | 2 → 2 → 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M02-external-g.mid) |
| 外部 G の再試聴 | X2G | 2 → 2 → 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M03-external-g-again.mid) |
| 内蔵 G の初回 | Q2G | 2 → 2 → 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M04-internal-g.mid) |
| 内蔵 G の再試聴 | Q2G | 2 → 2 → 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M05-internal-g-again.mid) |
| 外部 C の初回 | X1C | 1 → 1 → 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M06-external-c.mid) |
| 外部 C の再試聴 | X1C | 1 → 1 → 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M07-external-c-again.mid) |
| 内蔵 C を開き直す | Q1C | 1 → 1 → 1 | [60 → 60 → 60](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M08-internal-c-reopened.mid) |
| 内蔵 C の再試聴 | Q1C | 2 → 2 → 2 | [64 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M09-internal-c-again.mid) |
| 内蔵 C→G | Q6CtoG | 1 → 2 → 2 | [60 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M10-internal-cg.mid) |
| 外部 C→G | X6CtoG | 1 → 2 → 2 | [60 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M11-external-cg.mid) |
| Pattern1 が前面、全4行表示 | X6CtoG | 1 → 2 → 2 | [60 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M12-external-cg-style-front.mid) |
| Pattern1 自体の試聴、4だけ表示 | Pattern1 | 4 × 66 | [72 × 66](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M13-style-solo-4.mid) |
| Pattern1 が前面、4だけ表示 | X6CtoG | 1 → 2 → 2 | [60 → 64 → 64](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/midi/M14-external-cg-4-visible.mid) |

**固定 G** は内蔵と外部で各2回とも Variation **2**。MIDI 4本は全バイト一致した。**固定 C** の外部は2回とも **1**。内蔵は今回の最初の再生が **3**、別文書の試聴を挟んで開き直した回が **1**、続けた再試聴が **2**。内蔵 C が **1** だった回の MIDI は外部 C の2本と全バイト一致した。

**C→G** は内蔵・外部とも **1 → 2 → 2**。MIDI の最初の発音は384 tickのキー60。続く第3・第5小節の発音はキー64。書き出しを外し、倍率表示を x50% に戻した後の補助撮影では、**Offset 1.109秒**、位置線が第3小節の境界に達する前に赤い2を確認した。**1.266秒** の第3小節でも赤い2。赤い番号が2に変わる瞬間は追試に残る。

![内蔵 C の初回。赤い3、キー67](figures/var-style-08-m01-internal-c-before-0.jpg)

![外部 C の初回。Styles 行に Style1、MIDI はキー60](figures/var-style-09-m06-external-c-before-0.jpg)

![外部 C をそのまま再試聴](figures/var-style-10-m07-external-c-again-before-0.jpg)

![内蔵 C を開き直すと赤い1](figures/var-style-11-m08-internal-c-reopened-before-0.jpg)

![内蔵 C の再試聴は赤い2](figures/var-style-12-m09-internal-c-again-before-0.jpg)

![外部 G を先頭から再生](figures/var-style-13-m02-external-g-before-0.jpg)

![外部 G の2回目](figures/var-style-14-m03-external-g-again-before-0.jpg)

![内蔵 G の初回は赤い2](figures/var-style-15-m04-internal-g-later-0.jpg)

![内蔵 G も再試聴で赤い2](figures/var-style-16-m05-internal-g-again-before-0.jpg)

![内蔵 C→G。第3小節の直後、赤い2](figures/var-style-17-m10-internal-cg-start-0.jpg)

![内蔵 C→G の第3小節。位置線がさらに進む](figures/var-style-18-m10-internal-cg-after-0.jpg)

![外部 C→G。第3小節付近と Styles 行](figures/var-style-19-m11-external-cg-start-0.jpg)

![外部 C→G の後半](figures/var-style-20-m11-external-cg-later-0.jpg)

![倍率表示 x50%。Offset 1.109秒、第3小節の直前で赤い2](figures/var-style-21-slow-early-0.jpg)

![Offset 1.266秒、第3小節に進んだ時点でも赤い2](figures/var-style-22-slow-first-chord-0.jpg)

## Style の編集画面と Transport の対象

X6CtoG を開いた状態で **Tree > Style1 > Patterns > Pattern1** を開くと、前面も Transport も Pattern1 に切り替わる。Transport のリストから **X6CtoG.sgp: X6CtoG** を選ぶと、前面は Pattern1 のまま。先頭再生中の Pattern1 では赤い番号を検出せず、X6CtoG の MIDI は **1 → 2 → 2** だった。

Pattern1 の番号4をダブルクリックすると、表示が4だけになり、Transport も **Style1.stp: Pattern1** に切り替わった。Pattern1 自体の試聴では、赤い4を表示しながら6小節の範囲を折り返した。左側の停止ボタンを押した後も赤い4と位置線の移動が続いた。この回は右側の停止ボタンを押した後に MIDI が確定し、キー72を3音ずつ22周分、計66音出力した。各音は1536 tick間隔で、MIDI のテンポイベントは0件だった。

そのまま Transport だけ X6CtoG に選び直して再生すると、前面では直前の試聴の赤い4が残り、MIDI は **1 → 2 → 2**。内蔵、外部 Segment を前面にした回、Pattern1 の全表示と4だけの表示で外部を再生した回の4本が全バイト一致した。

![X6CtoG を開いたまま Tree の Style1 へ](figures/var-style-23-22-style-node-observed-0.jpg)

![Style1 の Patterns を展開](figures/var-style-24-23-expand-style-patterns-0.jpg)

![Pattern1 を開くと Transport は Pattern1](figures/var-style-25-24-style-pattern-foreground-0.jpg)

![編集中のウィンドウから Transport の候補を開く](figures/var-style-26-27-transport-target-list-1.jpg)

![Transport を X6CtoG に変えても前面は Pattern1](figures/var-style-27-28-select-x6-with-style-foreground-0.jpg)

![前面は Pattern1、再生対象は X6CtoG](figures/var-style-28-m12-external-cg-style-front-later-0.jpg)

![番号4をダブルクリック。編集操作で対象が Pattern1 に戻る](figures/var-style-29-29-style-isolate-4-observed-0.jpg)

![Pattern1 単独の試聴では赤い4](figures/var-style-30-m13-style-solo-4-later-0.jpg)

![6小節の範囲を折り返す単独試聴](figures/var-style-31-30-style-solo-play-observed-0.jpg)

![左側の停止ボタンを押した後も赤い4で再生が続く](figures/var-style-32-32-style-stop-observed-0.jpg)

![境界停止後、緑の再生ボタンへ戻る](figures/var-style-33-34-style-stop-after-boundary-0.jpg)

![4だけを表示した状態で X6CtoG を選び直す](figures/var-style-34-35-transport-with-4-isolated-1.jpg)

![前面は Pattern1 のまま、Transport の対象は X6CtoG](figures/var-style-35-36-pick-x6-with-4-isolated-0.jpg)

![Pattern1 の表示を保った状態の外部 Segment 再生](figures/var-style-36-m14-external-cg-4-visible-later-0.jpg)

Style の表示を1〜4に戻し、Project を閉じて、書き出しツールバーを非表示にした。ウィンドウを作業前の最大化状態に戻し、Tempo Modifier は x50%。Producer は開始時と同じ1プロセス。6つの作業用 Segment と Style1 は凍結入力と全バイト一致した。

掲載画面 37 枚、MIDI 14 本。 [画像と元の撮影](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/published-figures.json) · [照合結果](../../../work/original-gui/SEG-14-variation-style-reference/20261115T140917670746Z/audit.json)

![終了時に表示する4項目](figures/var-style-37-90-final-view-1.jpg)
