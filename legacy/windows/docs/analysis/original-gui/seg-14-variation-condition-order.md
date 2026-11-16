# SEG-14　Variation Choices の単一条件・複合条件と再生順

[調査計画](README.md) · [4列群の比較](seg-14-variation-chord-criteria.md) · [Reset と単独試聴の前回調査](seg-14-variation-order.md) · [素材と保存値](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/fixture.json) · [MIDI のイベント](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/measurements.json) · [フレームの集計](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/frames.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親と子のウィンドウは最大化（1280×752 px）。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示。MIDI を取得するときは Wave/MIDI Export Toolbar を追加。青い光と黒い矢印は操作ツールの表示。

![最初に開いた G2Only。G メジャー、4段のノート](figures/var-cond-01-04-g2only-open-0.jpg)

![Play の5候補。現在値は in random order](figures/var-cond-02-07-play-choices-2.jpg)

![Pattern タブの Reset Variation Order on Play がオフ](figures/var-cond-03-09-pattern-tab-random-1.jpg)

## 条件をそろえた素材

前回の Q2G を基に専用 Project の Segment 12点を作った。名前と GUID は素材ごとに分けた。内蔵 Pattern、1 Part、PChannel 11、6小節、1/4、100 BPM。Key Root は C。第1小節頭に G メジャーを置き、そのまま最後まで再生する。C4Both のコードは C メジャー。CC と Var Switch Point はない。各回、ノートは 384、1920、3456 tick（0.300、1.500、2.700秒）に開始し、長さ280 tick、Velocity 88。Variation 1〜4のキーは **60、64、67、72**。1〜4を有効にし、編集時にも全4行を表示して開く。Root・Type・Dest のセルは全選択。 [素材生成](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/prepare_order.py)

| 素材 | コード | 行1 | 行2 | 行3 | 行4 | Play | Reset |
| --- | --- | --- | --- | --- | --- | --- | --- |
| G2Only | G | I | V | i | IV | in random order | オフ |
| G4Only | G | I | I | i | V | in random order | オフ |
| G4Both | G | I | I | i | IV+V | in random order | オフ |
| G2And4 | G | I | V | i | V | in random order | オフ |
| GNoV | G | I | I | i | IV | in random order | オフ |
| G4OnlyReset | G | I | I | i | V | in random order | オン |
| G4BothReset | G | I | I | i | IV+V | in random order | オン |
| C4Both | C | I | I | i | IV+V | in random order | オフ |
| G4OnlyOrdOff | G | I | I | i | V | in order from first | オフ |
| G4BothOrdOff | G | I | I | i | IV+V | in order from first | オフ |
| G4OnlyOrdOn | G | I | I | i | V | in order from first | オン |
| G4BothOrdOn | G | I | I | i | IV+V | in order from first | オン |

## 画面の操作

1. Project Tree で対象の Segment をダブルクリックする。
2. Pattern Part 上段の音符と疑問符を押し、Variation Choices の行1〜4で Functions の黒字を読む。黒字のセルは条件が有効。右上の子ウィンドウの × で Segment に戻る。
3. Part のヘッダーを選択し、**F11 > Part** の **Play**、**Pattern** タブの **Reset Variation Order on Play** を確認する。今回の基準は **in random order**、Reset オフ。再生順の比較には **in order from first** も使った。プルダウンにはほかに **in order from random、with no repeats、by shuffling** が表示された。
4. **Wave/MIDI Export Toolbar** の MIDI 側の **…** で出力先を指定し、その右側のボタンで書き出しを待機させる。Transport Controls の **Play From Start** を押して自然終了させる。この時点の Tempo Modifier は x100%。再生中は Part の番号と赤い縦の位置線、Status Bar を撮影した。
5. ドキュメントを開いた最初の先頭再生と、画面の表示を変えずにそのまま再度押す先頭再生を取得する。単独試聴は番号 **4** をダブルクリックしてから同じ入口で再生。続いて番号 **1、2、3** を順にクリックして4段のノート表示を戻し、先頭再生する。ツールバー表示中、番号ボタンの中心座標は (290, 243)、(306, 243)、(323, 243)、(340, 243)。

![Part タブの Play に in order from first を表示](figures/var-cond-04-g4onlyordoff-part-tab-1.jpg)

![順番再生用の Reset オフ](figures/var-cond-05-g4onlyordoff-pattern-tab-1.jpg)

![順番再生用の Reset オン](figures/var-cond-06-g4onlyordon-pattern-tab-1.jpg)

![番号4をダブルクリック。最上段の3音を表示する](figures/var-cond-07-g4only-isolate-4-0.jpg)

![番号1、2、3も押して4段のノートを再表示](figures/var-cond-08-g4only-all-restored-0.jpg)

## in random order

表の各セルは、赤い番号と対応するMIDIキーを「番号（キー）」で示す。リンク先は個別の書き出し。1回の再生で、3つの Note On はすべて同じキーだった。

行2だけが V の G2Only は初回・再試聴とも **4（72）**。前回の Q2G は、同じ音符・コード・条件で **2（64）** だった。行4が V のみの G4Only は先頭再生2回で **4、3**、IV＋V の G4Both は **2、4**。番号4だけを表示した再生はどちらも **4（72）** になり、全4段を戻すと G4Only は **3（67）**、G4Both は **1（60）** だった。

V を含まない GNoV でも、全表示では番号1の3音を出力した。番号4だけを表示して再生すると、行4の Functions は IV の状態で **4（72）** になった。全4段の再表示後は **1（60）** に戻った。ここでの比較は Segment エディターを前面にして試聴した結果。

行2と行4の両方に V を置いた G2And4 は2回とも **1（60）**。Reset オンの V 単独と IV＋V はいずれも **4（72）→ 2（64）**。C メジャーで行1と2が I の C4Both は **4（72）→ 1（60）** だった。

| 素材 | 初回 | 再試聴 | 4だけ表示 | 全4段を再表示後 |
| --- | --- | --- | --- | --- |
| G2Only | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G2Only-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G2Only-again.mid) | — | — |
| G4Only | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Only-first.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Only-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Only-only4.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Only-after4.mid) |
| G4Both | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Both-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Both-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Both-only4.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Both-after4.mid) |
| G2And4 | [1（60）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G2And4-first.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G2And4-again.mid) | — | — |
| GNoV | [1（60）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/GNoV-first.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/GNoV-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/GNoV-only4.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/GNoV-after4.mid) |
| G4OnlyReset | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyReset-first.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyReset-again.mid) | — | — |
| G4BothReset | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothReset-first.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothReset-again.mid) | — | — |
| C4Both | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/C4Both-first.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/C4Both-again.mid) | — | — |

![行2だけに V。行4の黒字は IV](figures/var-cond-09-g2only-table-0.jpg)

![行4だけに V。行4の黒字は V のみ](figures/var-cond-10-g4only-table-0.jpg)

![行4に IV と V。行1と2は I](figures/var-cond-11-g4both-table-0.jpg)

![行2と行4に V](figures/var-cond-12-g2and4-table-0.jpg)

![行1と2に I、行3に i、行4に IV](figures/var-cond-13-gnov-table-0.jpg)

![G2Only。初回。赤い番号4、MIDI キー72](figures/var-cond-14-g2only-first-before-0.jpg)

![G2Only。再試聴。赤い番号4、MIDI キー72](figures/var-cond-15-g2only-again-before-0.jpg)

![G4Only。初回。赤い番号4、MIDI キー72](figures/var-cond-16-g4only-first-before-0.jpg)

![G4Only。再試聴。赤い番号3、MIDI キー67](figures/var-cond-17-g4only-again-before-0.jpg)

![G4Only。4だけ表示。赤い番号4、MIDI キー72](figures/var-cond-18-g4only-only4-before-0.jpg)

![G4Only。4段を再表示後。赤い番号3、MIDI キー67](figures/var-cond-19-g4only-after4-before-0.jpg)

![G4Both。初回。赤い番号2、MIDI キー64](figures/var-cond-20-g4both-first-before-0.jpg)

![G4Both。再試聴。赤い番号4、MIDI キー72](figures/var-cond-21-g4both-again-before-0.jpg)

![G4Both。4だけ表示。赤い番号4、MIDI キー72](figures/var-cond-22-g4both-only4-before-0.jpg)

![G4Both。4段を再表示後。赤い番号1、MIDI キー60](figures/var-cond-23-g4both-after4-before-0.jpg)

![GNoV。初回。赤い番号1、MIDI キー60](figures/var-cond-24-gnov-first-before-0.jpg)

![GNoV。再試聴。赤い番号1、MIDI キー60](figures/var-cond-25-gnov-again-before-0.jpg)

![GNoV。4だけ表示。赤い番号4、MIDI キー72](figures/var-cond-26-gnov-only4-before-0.jpg)

![GNoV。4段を再表示後。赤い番号1、MIDI キー60](figures/var-cond-27-gnov-after4-before-0.jpg)

![G2And4。初回。赤い番号1、MIDI キー60](figures/var-cond-28-g2and4-first-before-0.jpg)

![G2And4。再試聴。赤い番号1、MIDI キー60](figures/var-cond-29-g2and4-again-before-0.jpg)

![G4OnlyReset。初回。赤い番号4、MIDI キー72](figures/var-cond-30-g4onlyreset-first-before-0.jpg)

![G4OnlyReset。再試聴。赤い番号2、MIDI キー64](figures/var-cond-31-g4onlyreset-again-before-0.jpg)

![G4BothReset。初回。赤い番号4、MIDI キー72](figures/var-cond-32-g4bothreset-first-before-0.jpg)

![G4BothReset。再試聴。赤い番号2、MIDI キー64](figures/var-cond-33-g4bothreset-again-before-0.jpg)

![C4Both。初回。赤い番号4、MIDI キー72](figures/var-cond-34-c4both-first-before-0.jpg)

![C4Both。再試聴。赤い番号1、MIDI キー60](figures/var-cond-35-c4both-again-before-0.jpg)

## in order from first

Play を **in order from first** にした4素材では、V 単独と IV＋V で結果が一致した。Reset オフでは、初回 **2（64）**、表示を変えない再試聴 **4（72）**。Reset オンでは初回・再試聴とも **2（64）**。番号4だけを表示した試聴は4素材すべて **4（72）**、4段を再表示した再生はすべて **2（64）** だった。

G4BothOrdOff・G4BothOrdOn は初回録音前に対象の Variation Choices を開いて閉じた。後続の別起動でその開閉を単独で試し、オフの **2→4** とオンの **2→2** を再現した。 [in order from first と全表示再生前の操作](seg-14-variation-order-prior-audition.md)

IV＋V の Reset オフを撮影したフレームでは、初回は Offset **1.115秒**で番号2、再試聴は **1.158秒**で番号4。Reset オンの再試聴は **1.251秒**で番号2。各画像の赤い縦線は位置を示し、赤い番号はそのとき再生されていた Variation を示した。

| 素材 | 初回 | 再試聴 | 4だけ表示 | 全4段を再表示後 |
| --- | --- | --- | --- | --- |
| G4OnlyOrdOff | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOff-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOff-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOff-only4.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOff-after4.mid) |
| G4BothOrdOff | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOff-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOff-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOff-only4.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOff-after4.mid) |
| G4OnlyOrdOn | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOn-first.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOn-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOn-only4.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOn-after4.mid) |
| G4BothOrdOn | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOn-first.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOn-again.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOn-only4.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOn-after4.mid) |
![G4OnlyOrdOff。初回。赤い番号2、MIDI キー64](figures/var-cond-36-g4onlyordoff-first-before-0.jpg)

![G4OnlyOrdOff。再試聴。赤い番号4、MIDI キー72](figures/var-cond-37-g4onlyordoff-again-before-0.jpg)

![G4OnlyOrdOff。4だけ表示。赤い番号4、MIDI キー72](figures/var-cond-38-g4onlyordoff-only4-before-0.jpg)

![G4OnlyOrdOff。4段を再表示後。赤い番号2、MIDI キー64](figures/var-cond-39-g4onlyordoff-after4-before-0.jpg)

![G4BothOrdOff。初回。赤い番号2、MIDI キー64](figures/var-cond-40-g4bothordoff-first-before-0.jpg)

![G4BothOrdOff。再試聴。赤い番号4、MIDI キー72](figures/var-cond-41-g4bothordoff-again-before-0.jpg)

![G4BothOrdOff。4だけ表示。赤い番号4、MIDI キー72](figures/var-cond-42-g4bothordoff-only4-before-0.jpg)

![G4BothOrdOff。4段を再表示後。赤い番号2、MIDI キー64](figures/var-cond-43-g4bothordoff-after4-before-0.jpg)

![G4OnlyOrdOn。初回。赤い番号2、MIDI キー64](figures/var-cond-44-g4onlyordon-first-before-0.jpg)

![G4OnlyOrdOn。再試聴。赤い番号2、MIDI キー64](figures/var-cond-45-g4onlyordon-again-before-0.jpg)

![G4OnlyOrdOn。4だけ表示。赤い番号4、MIDI キー72](figures/var-cond-46-g4onlyordon-only4-before-0.jpg)

![G4OnlyOrdOn。4段を再表示後。赤い番号2、MIDI キー64](figures/var-cond-47-g4onlyordon-after4-before-0.jpg)

![G4BothOrdOn。初回。赤い番号2、MIDI キー64](figures/var-cond-48-g4bothordon-first-before-0.jpg)

![G4BothOrdOn。再試聴。赤い番号2、MIDI キー64](figures/var-cond-49-g4bothordon-again-before-0.jpg)

![G4BothOrdOn。4だけ表示。赤い番号4、MIDI キー72](figures/var-cond-50-g4bothordon-only4-before-0.jpg)

![G4BothOrdOn。4段を再表示後。赤い番号2、MIDI キー64](figures/var-cond-51-g4bothordon-after4-before-0.jpg)

## Project を開き直した対照

同じ Producer プロセスで **File > Close Project PatternExtra**。保存確認で **No All** を押し、同じ Project を開き直した。Segment 12点の作業ファイルは、試聴前に凍結したファイルと全バイト一致。比較した5点のうち、G2Only は初回の **4（72）** から再読込後の **2（64）** に変わった。G4Both、G4OnlyOrdOff、G4BothOrdOn は **2（64）→ 4（72）**。G4Only は両方 **4（72）**。Reset オンの G4BothOrdOn でも初回は前の Project と再読込後で異なった。後続の別起動では、G4BothOrdOff と同じ文書識別子で Reset をオン・オフ各2回比較した。 [別起動後の Reset](seg-14-variation-reset-restart.md)

![Project を閉じるときの保存確認。再読込前は No All](figures/var-cond-52-61-before-readback-close-close-project-1.jpg)

| 素材 | 前の Project での初回 | 開き直した後の初回 |
| --- | --- | --- |
| G2Only | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G2Only-first.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G2Only-reopen.mid) |
| G4Only | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Only-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Only-reopen.mid) |
| G4Both | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Both-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4Both-reopen.mid) |
| G4OnlyOrdOff | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOff-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4OnlyOrdOff-reopen.mid) |
| G4BothOrdOn | [2（64）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOn-first.mid) | [4（72）](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/midi/G4BothOrdOn-reopen.mid) |
![G2Only。Project 再読込後。赤い番号2、MIDI キー64](figures/var-cond-53-g2only-reopen-before-0.jpg)

![G4Only。Project 再読込後。赤い番号4、MIDI キー72](figures/var-cond-54-g4only-reopen-before-0.jpg)

![G4Both。Project 再読込後。赤い番号4、MIDI キー72](figures/var-cond-55-g4both-reopen-before-0.jpg)

![G4OnlyOrdOff。Project 再読込後。赤い番号4、MIDI キー72](figures/var-cond-56-g4onlyordoff-reopen-before-0.jpg)

![G4BothOrdOn。Project 再読込後。赤い番号4、MIDI キー72](figures/var-cond-57-g4bothordon-reopen-before-0.jpg)

## 判定に使ったものと再開時の状態

原版ヘルプには、試聴時の候補に表示中の Variation を使い、番号のダブルクリックで単独試聴に切り替える操作が載っている。今回の同じ G メジャーでも、Part の Play と Reset の組み合わせ、番号4だけを表示する操作、再試聴の順で出力が変わった。観測範囲は開いた Segment の内蔵 Pattern と先頭再生。Style 参照時と、Segment エディターを閉じた状態での選択は追試に残す。 [原版ヘルプの Auditioning Variations](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/auditioningvariations.htm)

画面 59 枚と MIDI 43 本。MIDI の形式は768 tick／四分音符。各試行のファイルにはチャンネル11の Note On と Note Off が3件ずつあり、キーは画面の赤い番号と照合した。4だけを表示した時点と、4段を表示し直した時点では青いノートの段も照合した。終了時は Producer 1プロセス、Project を閉じ、Wave/MIDI Export Toolbar を隠して開始時の x50% に戻した。 [ノート表示の集計](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/displayed-notes.json) · [証拠の対応](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/published-figures.json) · [照合結果](../../../work/original-gui/SEG-14-variation-condition-order/20261115T093314952Z/audit.json)

![終了時の View。表示は4項目](figures/var-cond-58-90-final-view-1.jpg)

![Project を閉じ、x50% に戻した状態](figures/var-cond-59-92-final-idle-0.jpg)
