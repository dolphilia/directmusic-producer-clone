# SEG-14　外部 Style の Pattern とコード転回

[調査計画](README.md) · [Style Track の参照](seg-14-pattern-style.md) · [内蔵 Pattern の比較](seg-14-chord-inversion-range.md) · [素材と出自](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/fixture.json) · [保存値と MIDI イベント](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/measurements.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。全景1280×752 px、Properties 391×200 px。青い光と太い黒矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。MIDI 採取中に Wave/MIDI Export Toolbar を追加し、Tempo Modifier を x100% にした。

## 外部参照を持つ2つの Project

Wide と Narrow に **Project2** を1つずつ用意した。両方の **Segment2** は6小節、1/4・4グリッド、100 BPM。第1小節は **1CM7**、第3小節は **2BM7**。同じ名前と GUID の **Style1.stp** をそれぞれの Project 内から参照する。最初の Style は第1小節の先頭、Band1 も第1小節。Time Sig の 1/4 は灰色で表示された。 [前回の Style 素材](seg-14-style-seed.md) · [今回の素材作成](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/prepare_external_inversion.py)

[内蔵 Pattern の校正で保存したノート](seg-14-chord-inversion-range.md#校正と比較素材)から作った同じ21件のレコードを **Style1 > Pattern1** に入れた。Variation 1、PChannel 1、Default Play Mode **Chord/Scale**、**Chord Level 3**。Wide は **C0〜G10（0〜127）**、Narrow は **G4〜G6（55〜79）**。Part タブの自動音域は両方オフ。

![広い音域用の Project2 を選択](figures/style-inversion-01-02-wide-project-path-1.jpg)

![Segment2 の第1小節。1CM7、Style1、Band1](figures/style-inversion-02-04-wide-open-0.jpg)

![Style Properties で第1小節の参照先を確認](figures/style-inversion-03-06-wide-style-reference-1.jpg)

![狭い音域用 Project2 を別フォルダーから開く](figures/style-inversion-04-30-open-narrow-path-1.jpg)

![狭い音域用の Segment2。Timeline の内容は同じ](figures/style-inversion-05-32-narrow-open-0.jpg)

## Segment の Style 参照と Pattern1 の編集面

1. Segment2 の **Styles** の第1小節を選択して **F11**。Style Properties に参照先 **Style1** が出る。Timeline の Chord 行には **1CM7／2BM7** が並ぶ。
2. Project Tree の **Style1.stp > Style1 > Patterns > Pattern1** を展開し、Pattern1 をダブルクリック。タイトルは **Pattern: Style1 - Pattern1**。このエディターに出るコードは **(M) Chords for 1CM7**。6小節の演奏素材を編集する。
3. Pattern1 の **1(1): 1** のヘッダーから F11。**Style1 - Pattern1 - 1 Part Properties** の Part タブに PChannel、Inversion Boundaries、Chord Level が出る。Wave/MIDI Export Toolbar を表示したときのヘッダー付近は (223, 198)。Project Tree の Segment2 に戻ると、再生対象も Segment2 に戻る。

![外部 Style を参照する Segment の Chord セルのメニュー](figures/style-inversion-06-12-external-chord-context-1.jpg)

![Style1.stp の Patterns 以下に Pattern1](figures/style-inversion-07-15-wide-pattern-tree-0.jpg)

![Pattern1 の編集面。コードは 1CM7、6小節](figures/style-inversion-08-17-wide-pattern-layout-0.jpg)

![Style の Part。広い音域、PChannel 1、Chord Level 3](figures/style-inversion-09-18-wide-style-part-properties-1.jpg)

![Segment2 に戻った時点の再生対象](figures/style-inversion-10-20-wide-segment-front-open-0.jpg)

![狭い音域用の Pattern1](figures/style-inversion-11-36-narrow-pattern-editor-0.jpg)

![G4〜G6、Chord/Scale、Chord Level 3](figures/style-inversion-12-37-narrow-style-part-properties-1.jpg)

## Segment 側で転回を禁止する

Segment2 の **2BM7** を選んで **F11 > Chord Inversion**。Level 3 の Next（185, 126）を順に押し、現在の候補の **Legal?**（339, 130）を切り替えた。座標は Properties 左上が原点。**Chord/Scale** に戻ってから閉じ、**File > Save Segment2.sgp**。Style1 のノートを保ったまま Segment 側の設定を変え、同じ **Play From Start** から MIDI を得た。

この試行で変えたコードの値は、2BM7 の **Level 3 の転回マスク**。1CM7 と、2BM7 のほかの3レベルのルート、構成音、スケール、転回マスクは保存値が一致した。最初の Undo 後の保存は第2転回を禁止した `0xF0FF0F`。続けて **Edit > Undo Change Chord** を実行すると初期値 `0xFFFFFF` に戻った。 [最初の Undo 後](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/52-undo-second-off.sgp) · [次の Undo 後](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/55-menu-undo-chord.sgp)

同じコードの Properties を開き直したとき、前に表示した転回候補が残った。第3転回から Next を押すと、ルート位置、第1転回、第2転回と進む。右鍵盤の最初の赤い鍵とチェック欄の画素で照合した。**M06** の試行で実際に禁止したのは **第1・第3転回**。撮影時のファイル名はそのままにし、表と画像には画面で照合した条件を記した。第2・第3転回を禁止した試行は **M07**。 [候補とチェック欄の測定](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/candidate-pixels.json)

![2BM7 の Chord Inversion。Level 3 はルート位置](figures/style-inversion-13-21-wide-b-inversion-inversion-1.jpg)

![広い音域で第1転回を禁止](figures/style-inversion-14-23-wide-off-1-1.jpg)

![広い音域で第2転回を禁止](figures/style-inversion-15-23-wide-off-2-1.jpg)

![広い音域で第3転回を禁止](figures/style-inversion-16-23-wide-off-3-1.jpg)

![Segment2 の Save コマンド](figures/style-inversion-17-26-wide-root-only-file-menu-1.jpg)

![狭い音域。第2転回の Legal? がオン](figures/style-inversion-18-42-narrow-second-1.jpg)

![第2転回だけ禁止](figures/style-inversion-19-43-narrow-second-off-1.jpg)

![Edit の Undo Change Chord](figures/style-inversion-20-48-narrow-edit-menu-1.jpg)

![1回目の Undo 後に開いた Edit](figures/style-inversion-21-53-undo-menu-second-check-1.jpg)

![初期マスクに戻した後の第3転回](figures/style-inversion-22-57-third-only-next-3-1.jpg)

![第3転回だけ禁止](figures/style-inversion-23-60-narrow-third-off-1.jpg)

![同じコードのプロパティを開き直すと、第3転回が残る](figures/style-inversion-24-64-test-second-and-third-inversion-1.jpg)

![最初の Next でルート位置へ戻る](figures/style-inversion-25-65-both-next-first-1.jpg)

![続く Next は第1転回](figures/style-inversion-26-66-both-next-second-1.jpg)

![ここで禁止した候補は第1転回](figures/style-inversion-27-67-narrow-second-also-off-1.jpg)

![第2転回は許可されたまま](figures/style-inversion-28-68-both-third-already-off-1.jpg)

![第1・第3転回を禁止した時点の第1転回](figures/style-inversion-29-74-point-away-first-1.jpg)

![第1転回を再許可](figures/style-inversion-30-76-first-checked-clean-1.jpg)

![第2転回の禁止を画面で確認](figures/style-inversion-31-79-second-off-clean-1.jpg)

![続く第3転回も禁止のまま](figures/style-inversion-32-81-third-off-clean-1.jpg)

![最後に第1転回を禁止](figures/style-inversion-33-88-first-is-off-clean-1.jpg)

## MIDI の比較

どの試行でも、1CM7 区間は **60、62、64、65、67、69、71**。全21音の時刻、Velocity 100、長さ191 tick が一致した。MIDI のチャンネルは1。広い音域では、全候補を許可したときとルート位置だけ許可したときの音高が一致し、前回の内蔵 Pattern とも同じだった。

- **G4〜G6、全候補を許可**。2BM7 第1組の末尾2音は **80、82 → 68、70**。第2組では先頭5音が12半音、末尾2音が24半音下がった。第2転回だけを禁止した試行も同じ。
- **第3転回を禁止**。第1組の末尾2音が **80、82** に戻り、G6 の上限79を越えた。第2・第3転回を禁止した試行も同じ。
- **第1・第3転回を禁止**。第2組の先頭3音が **83、85、87** に戻り、残り4音は **76、78、68、70**。
- **ルート位置だけを許可**。狭い音域でも21音すべてが広い音域と同じキーになった。

この比較で音域を越えたのは High 側。各ノートの実際のキーを下表に示す。 [同梱ヘルプの Chord Inversion](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/chordinversiontab.htm) · [同梱ヘルプの Inversion Boundaries](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/inversionboundaries.htm)

| Style の Low〜High | 条件 | Level 3 のマスク | 2BM7 第1組 | 2BM7 第2組 | 記録 |
| --- | --- | --- | --- | --- | --- |
| 0〜127 | 全候補を許可 | 0xFFFFFF | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/inputs/Wide/Project2/Segment2.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M01-wide-all.mid) |
| 0〜127 | ルート位置のみ | 0x000000 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/26-wide-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M02-wide-root-only.mid) |
| 55〜79 | 全候補を許可 | 0xFFFFFF | 71／73／75／76／78／68／70 | 71／73／75／76／78／68／70 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/inputs/Narrow/Project2/Segment2.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M03-narrow-all.mid) |
| 55〜79 | 第2転回を禁止 | 0xF0FF0F | 71／73／75／76／78／68／70 | 71／73／75／76／78／68／70 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/46-narrow-second-off.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M04-narrow-second-off.mid) |
| 55〜79 | 第3転回を禁止 | 0x07F07F | 71／73／75／76／78／80／82 | 71／73／75／76／78／68／70 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/63-narrow-third-off.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M05-narrow-third-off.mid) |
| 55〜79 | 第1・第3転回を禁止 | 0x060060 | 71／73／75／76／78／80／82 | 83／85／87／76／78／68／70 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/70-narrow-second-third-off.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M06-narrow-second-third-off.mid) |
| 55〜79 | 第2・第3転回を禁止 | 0x00F00F | 71／73／75／76／78／80／82 | 71／73／75／76／78／68／70 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/83-narrow-second-third-confirmed.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M07-narrow-second-third-confirmed.mid) |
| 55〜79 | ルート位置のみ | 0x000000 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/90-narrow-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M08-narrow-root-only.mid) |
| 55〜79 | ルート位置のみ、再読込 | 0x000000 | 71／73／75／76／78／80／82 | 83／85／87／88／90／92／94 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/90-narrow-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M09-narrow-root-reopened.mid) |
| 55〜79 | Level 3 はルート位置のみ、Style は Level 2 | 0x000000 | 71／73／75／76／78／68／70 | 71／73／75／76／78／68／70 | [SGP](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/90-narrow-root-only.sgp) · [MIDI](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/midi/M10-narrow-style-level2.mid) |

![View から Wave/MIDI Export Toolbar を追加](figures/style-inversion-34-09-midi-wide-on-view-1.jpg)

![広い音域の基準再生、第1小節側](figures/style-inversion-35-m01-wide-all-c-0.jpg)

![広い音域、2BM7 でルート位置だけ許可](figures/style-inversion-36-m02-wide-root-only-b-0.jpg)

![狭い音域、全候補を許可した再生](figures/style-inversion-37-m03-narrow-all-b-0.jpg)

![狭い音域、第2転回を禁止](figures/style-inversion-38-m04-narrow-second-off-b-0.jpg)

![狭い音域、第3転回を禁止](figures/style-inversion-39-m05-narrow-third-off-b-0.jpg)

![狭い音域、第1・第3転回を禁止](figures/style-inversion-40-m06-narrow-second-third-off-b-0.jpg)

![狭い音域、第2・第3転回を禁止](figures/style-inversion-41-m07-narrow-second-third-confirmed-b-0.jpg)

![狭い音域、ルート位置だけ許可](figures/style-inversion-42-m08-narrow-root-only-b-0.jpg)

## 再読込

同じ Producer で Narrow の Project を閉じて開き直した。2BM7 の Level 3 はルート位置から表示され、Next で第1・第2・第3転回の Legal? がオフと確認できた。先頭から再生して得た21音は閉じる前と一致した。 [ルート位置のみの保存](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/90-narrow-root-only.sgp)

![狭い音域の Project を閉じる](figures/style-inversion-43-92-close-narrow-project-file-1.jpg)

![同じ Project を開き直した Segment2](figures/style-inversion-44-94-narrow-reopen-open-0.jpg)

![再読込時のルート位置。Legal? はオン](figures/style-inversion-45-95-readback-inversion-inversion-1.jpg)

![再読込時の第1転回は禁止](figures/style-inversion-46-96-readback-first-off-1.jpg)

![再読込時の第2転回も禁止](figures/style-inversion-47-97-readback-second-off-1.jpg)

![再読込時の第3転回も禁止](figures/style-inversion-48-98-readback-third-off-1.jpg)

![再読込後に 2BM7 を再生](figures/style-inversion-49-m09-narrow-root-reopened-b-0.jpg)

## Style の Chord Level を変えた対照

Narrow の Style1 を開き、Part の Chord Level を **3 → 2** に変更して保存した。Low／High と21音のノートレコードは初期の Narrow と一致。Segment2 の保存はそのまま。2BM7 の Level 2 は全候補を許可しているため、書き出した21音は Narrow で全候補を許可した比較と一致した。 [Level 2 の Style 保存](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/saved/109-native-style-level2.stp)

最後に Project を閉じ、View は調査用の4項目、Tempo Modifier は x50%。Producer は1プロセスで応答中。

![再読込後の Pattern1 で対照の準備](figures/style-inversion-50-104-control-pattern-editor-0.jpg)

![Style の Part で Chord Level の一覧を開く](figures/style-inversion-51-106-chord-level-list-2.jpg)

![同じ G4〜G6 で Style の Chord Level を2に変更](figures/style-inversion-52-107-show-level2-1.jpg)

![変更を Style1.stp に保存](figures/style-inversion-53-109-native-style-level2-file-menu-1.jpg)

![Level 3 の禁止を保存した Segment2 に戻り、Style の Level 2 で再生](figures/style-inversion-54-m10-narrow-style-level2-b-0.jpg)

音域の下側は、同じ21音を使い、別のコード 1FM7 で比較した。 [外部 Style の Low と転回許可](seg-14-external-style-low.md)

画面 56 枚、原版保存 9 点、MIDI 10 本。 [照合](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/audit.json) · [画像の出典](../../../work/original-gui/SEG-14-external-style-inversion/20261115T120347092517Z/published-figures.json)

![作業終了時の View の4項目](figures/style-inversion-55-116-final-view-1.jpg)

![Project を閉じ、Tempo Modifier を x50% に戻した Producer](figures/style-inversion-56-118-final-idle-0.jpg)
