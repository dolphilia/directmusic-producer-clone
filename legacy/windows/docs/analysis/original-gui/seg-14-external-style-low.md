# SEG-14　外部 Style の Low と転回許可

[調査計画](README.md) · [外部 Style の High と転回許可](seg-14-external-style-inversion.md) · [Chord Inversion の候補別試聴](seg-14-chord-audition.md) · [入力と出自](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/fixture.json) · [採取したイベント](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/measurements.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親子を最大化。全景1280×752 px、Chord Properties と Part Properties は391×200 px。青い光と太い黒矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。MIDI 採取中は Wave/MIDI Export Toolbar、Tempo Modifier x100%。

## 同じ21音で Low を比較する

[外部 Style の Narrow 入力](seg-14-external-style-inversion.md)から4つの Project2 を用意した。**Style1 > Patterns > Pattern1** のノートは21件、Variation 1、PChannel 1、Chord/Scale、Chord Level 3。Segment2 は6小節、1/4・4グリッド、100 BPM。第1小節は **1CM7**。第3小節からは **1FM7** を使った。Segment2 はどの Project でも同じファイルで、対照の Style1 は Low／High のバイトだけを変更した。自動音域はオフ。 [素材の作成](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/prepare_low.py)

| Project | Low | High |
| --- | --- | --- |
| Wide | C0（0） | G10（127） |
| AtF4 | F4（53） | G6（79） |
| LowG4 | G4（55） | G6（79） |
| LowC5 | C5（60） | G6（79） |

Pattern1 のヘッダーから **F11** を押すと **Style1 - Pattern1 - 1 Part Properties**。Segment2 へ戻り、1FM7 を選んで **F11 > Chord Inversion**。ここでは Style 側の Low と Segment 側の Legal? をそれぞれ確認した。

![Wide の Project2 を選択](figures/style-low-01-02-wide-project-path-1.jpg)

![第1小節は 1CM7、第3小節は 1FM7。外部 Style1 を参照](figures/style-low-02-02-wide-segment-open-0.jpg)

![Wide は C0〜G10、Chord Level 3](figures/style-low-03-70-wide-style-part-properties-1.jpg)

![AtF4 は同じ構成を持つ別の Project](figures/style-low-04-06-at-f4-project-path-1.jpg)

![Low を対象音 F4 と同じにした対照](figures/style-low-05-66-at-f4-style-part-properties-1.jpg)

![LowG4 を開いた直後](figures/style-low-06-08-low-g4-segment-open-0.jpg)

![Style1 の Pattern1。記録された21音の編集面](figures/style-low-07-09-g4-style-editor-0.jpg)

![Low G4、High G6。Part の Chord/Scale と Level 3](figures/style-low-08-09-g4-style-part-properties-1.jpg)

![LowC5 の Segment2](figures/style-low-09-28-low-c5-segment-open-0.jpg)

![LowC5 の Pattern1。同じ6小節と Variation 1](figures/style-low-10-29-c5-style-editor-0.jpg)

![Low C5、High G6。自動設定オフ](figures/style-low-11-29-c5-style-part-properties-1.jpg)

## 転回候補を切り替える

1FM7 の **Chord Inversion** では、上から2段目が Level 3。各段の **Next** で、右側の鍵盤がルート位置 → 第1転回 → 第2転回 → 第3転回 → ルート位置の順に切り替わる。右隣の **Legal?** は、そのとき右の鍵盤に表示されている候補の許可を切り替える。ルート位置のチェックをクリックすると、チェックは入ったままだった。左の鍵盤には元のコードが表示される。

同じ 1FM7 の Properties を閉じて開き直すと、G4 の条件では第1転回、C5 の条件では第2転回を表示したままだった。右側の鍵盤の赤いキーの位置とチェックの前後を照合して、候補を識別した。編集後は **Chord/Scale** に戻して閉じ、**File > Save** で原版の Segment2 を保存した。5点の保存を比較すると、転回マスクが変わったのは 1FM7 の Level 3 で、1CM7 と 1FM7 の他の3レベルに変化はなかった。 [鍵盤とチェックの計測](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/candidate-pixels.json)

![1FM7 の Chord Properties](figures/style-low-12-11-g4-inversion-open-1.jpg)

![Level 3 のルート位置](figures/style-low-13-12-g4-root-before-1.jpg)

![G4 の条件。第1転回を表示し、Legal? はオン](figures/style-low-14-13-g4-first-allowed-1.jpg)

![G4 の条件で第1転回を禁止](figures/style-low-15-14-g4-first-off-1.jpg)

![第1転回を禁止した Segment2 の保存](figures/style-low-16-16-g4-first-off-file-menu-1.jpg)

![同じコードのプロパティを再表示。第1転回のまま](figures/style-low-17-18-g4-remembered-candidate-1.jpg)

![第2転回はまだ許可](figures/style-low-18-19-g4-second-on-1.jpg)

![G4 の条件で第2転回を禁止](figures/style-low-19-20-g4-second-off-1.jpg)

![G4 の条件で第3転回も禁止](figures/style-low-20-22-g4-third-off-1.jpg)

![ルート位置で Legal? をクリックしてもオン](figures/style-low-21-24-g4-root-checkbox-1.jpg)

![C5 の比較に移り、ルート位置から開始](figures/style-low-22-32-c5-root-before-1.jpg)

![C5 の第1転回はオン](figures/style-low-23-33-c5-first-on-1.jpg)

![C5 の第2転回。切替直前](figures/style-low-24-34-c5-second-on-1.jpg)

![C5 の第2転回を禁止](figures/style-low-25-35-c5-second-off-1.jpg)

![再表示後も第2転回の位置と禁止状態を保持](figures/style-low-26-39-c5-remembered-candidate-1.jpg)

![第3転回の次でルート位置に戻る](figures/style-low-27-41-c5-back-to-root-1.jpg)

![C5 で第1転回も禁止](figures/style-low-28-43-c5-first-also-off-1.jpg)

![第1・第2転回を禁止した状態で、第3転回はオン](figures/style-low-29-49-c5-third-still-on-1.jpg)

![C5 で第3転回も禁止](figures/style-low-30-50-c5-third-off-1.jpg)

![C5 のルート位置だけを許可した原版保存](figures/style-low-31-53-c5-root-only-file-menu-1.jpg)

## MIDI の音高と境界

Wave/MIDI Export Toolbar で採取した MIDI では、各条件とも21音。768 ticks／四分音符、100 BPM、MIDI チャンネル1で、発音時刻、ベロシティ、ノート長は一致した。1CM7 区間の7音は 60・62・64・65・67・69・71、1FM7 後半の7音は 65・67・69・70・72・74・76 で共通。下表は違いが出た 1FM7 前半の7音を発音順に示す。

- Low と同じ **F4（53）** は53のまま。Low を **G4（55）** に上げて全候補を許可すると F4 が **65** へ1オクターブ上がり、Low と同じ G4 は55のままだった。第1転回を禁止すると F4 は53に戻る。
- Low を **C5（60）** にして全候補を許可すると、F4・G4・A4・B♭4 がそれぞれ **65・67・69・70** へ1オクターブ上がる。C5 自体は60のまま。第2転回だけを禁止すると A4・B♭4 が **57・58** に戻り、第1転回も禁止すると F4・G4 も **53・55** に戻った。
- G4 と C5 の両条件で、許可をルート位置だけにすると元の7音がそのまま出た。この 1FM7・Chord Level 3 では、Low 未満でも候補が許可されているかどうかで音高が変わる。 [上側の境界を測った別条件](seg-14-external-style-inversion.md)

| Project | Low〜High | 1FM7 の Level 3 | マスク | 1FM7 前半の7音 | 証拠 |
| --- | --- | --- | --- | --- | --- |
| Wide | 0〜127 | 全候補を許可 | 0xFFFFFF | 53／55／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/inputs/Wide/Project2/Segment2.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M01-wide-all.mid) |
| AtF4 | 53〜79 | 全候補を許可 | 0xFFFFFF | 53／55／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/inputs/AtF4/Project2/Segment2.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M02-at-f4-all.mid) |
| LowG4 | 55〜79 | 全候補を許可 | 0xFFFFFF | 65／55／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/inputs/LowG4/Project2/Segment2.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M03-low-g4-all.mid) |
| LowG4 | 55〜79 | 第1転回を禁止 | 0xFE0FE0 | 53／55／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/saved/16-g4-first-off.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M04-low-g4-first-off.mid) |
| LowG4 | 55〜79 | ルート位置のみ | 0x000000 | 53／55／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/saved/26-g4-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M05-low-g4-root-only.mid) |
| LowC5 | 60〜79 | 全候補を許可 | 0xFFFFFF | 65／67／69／70／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/inputs/LowC5/Project2/Segment2.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M06-low-c5-all.mid) |
| LowC5 | 60〜79 | 第2転回を禁止 | 0xF0FF0F | 65／67／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/saved/37-c5-second-off.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M07-low-c5-second-off.mid) |
| LowC5 | 60〜79 | 第1・第2転回を禁止 | 0xF00F00 | 53／55／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/saved/45-c5-first-second-off.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M08-low-c5-first-second-off.mid) |
| LowC5 | 60〜79 | ルート位置のみ | 0x000000 | 53／55／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/saved/53-c5-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M09-low-c5-root-only.mid) |
| LowC5 | 60〜79 | ルート位置のみ、再読込 | 0x000000 | 53／55／57／58／60／62／64 | [SGP](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/saved/53-c5-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/midi/M10-low-c5-root-reopened.mid) |

![View から MIDI 書き出し用ツールバーを表示](figures/style-low-32-04-show-export-view-1.jpg)

![広い音域の 1FM7 区間](figures/style-low-33-m01-wide-all-b-0.jpg)

![Low と対象音が F4 で等しい条件](figures/style-low-34-m02-at-f4-all-b-0.jpg)

![G4 の全候補許可で書き出し](figures/style-low-35-m03-low-g4-all-b-0.jpg)

![G4 で第1転回だけを禁止](figures/style-low-36-m04-low-g4-first-off-b-0.jpg)

![G4 でルート位置だけ許可](figures/style-low-37-m05-low-g4-root-only-b-0.jpg)

![C5 の全候補許可で書き出し](figures/style-low-38-m06-low-c5-all-b-0.jpg)

![C5 で第2転回だけを禁止](figures/style-low-39-m07-low-c5-second-off-b-0.jpg)

![C5 で第1・第2転回を禁止](figures/style-low-40-m08-low-c5-first-second-off-b-0.jpg)

![C5 でルート位置だけ許可](figures/style-low-41-m09-low-c5-root-only-b-0.jpg)

## 保存の再読込

C5 の条件をルート位置のみで保存し、同じ Producer プロセスで Project を閉じて開き直した。1FM7 のプロパティを再表示すると右側はルート位置で、第1・第2・第3転回はいずれも禁止。再読み込み後の書き出しは、閉じる前の MIDI と全バイト一致した。保存した Segment2 と作業側のファイル、4条件の Style1 とそれぞれの入力のハッシュも照合した。

採取後は Project を閉じ、Wave/MIDI Export Toolbar を非表示にし、Tempo Modifier を開始時の x50% に戻した。

![狭い音域の Project を閉じる](figures/style-low-42-55-close-c5-file-1.jpg)

![再読込した Segment2](figures/style-low-43-56-c5-reopen-segment-open-0.jpg)

![再読込直後はルート位置。Legal? はオン](figures/style-low-44-58-reopened-root-1.jpg)

![再読込した第1転回は禁止](figures/style-low-45-59-reopened-first-off-1.jpg)

![再読込した第2転回は禁止](figures/style-low-46-60-reopened-second-off-1.jpg)

![再読込した第3転回は禁止](figures/style-low-47-61-reopened-third-off-1.jpg)

![再読込後の1FM7区間を書き出し](figures/style-low-48-m10-low-c5-root-reopened-b-0.jpg)

画面 50 枚、原版保存 5 点、MIDI 10 本。 [照合](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/audit.json) · [画像と元の撮影](../../../work/original-gui/SEG-14-external-style-low/20261115T125610335328Z/published-figures.json)

![View の調査用4項目](figures/style-low-49-75-final-view-1.jpg)

![Project を閉じて x50% に戻した Producer](figures/style-low-50-77-final-idle-0.jpg)
