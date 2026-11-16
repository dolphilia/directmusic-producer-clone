# SEG-14　Root・Type・Dest の再試聴と表示の切替

[調査計画](README.md) · [前回のコード条件と MIDI](seg-14-variation-chord-criteria.md) · [内蔵 Pattern と外部 Style](seg-14-variation-style-reference.md) · [試験入力と保存値](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/fixture.json) · [MIDI の全イベント](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/measurements.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の作業用コピー。全景1166×319 px。スクリーンキーボードと重ならない位置で撮影した。右側まで広げて **Dest** の右端を入れ、上段の条件と再生中の番号を記録した。青い光と黒い矢印は操作ツールの表示。View は調査用の4項目。採取中だけ Wave/MIDI Export Toolbar を表示し、Tempo Modifier は x100%。

## 表と再生をそろえる

前回の3つの Segment を別の Project フォルダーへ複製した。各文書は6小節、1/4・4グリッド・100 BPM、内蔵 Pattern に1 Part、PChannel 11。行1〜3のノートは表示マスク `0x7`、4〜32は無効。Part の **Play** は **in random order**、**Lock ID** は **None**。**Reset Variation Order on Play** はオフ。コードは R1C と T1Tri が C メジャーのまま、Z1FtoC は第1小節 F メジャー、第3小節 C メジャー。 [試験素材を照合したスクリプト](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/prepare_criteria_replay.py)

| Segment | 比較する列 | 行1 | 行2 | 行3 |
| --- | --- | --- | --- | --- |
| R1C | Root | S | b | # |
| T1Tri | Type | tri | 6.7 | Com |
| Z1FtoC | Dest | → I | → V | → Oth |

1. Project Tree から Segment を前面にし、Part の音符と疑問符を押して Variation Choices の表を撮影する。表を閉じて先頭に戻る。
2. MIDI 側の **…** から出力名を選び、右のボタンで記録待機。**Play From Start** で自然終了まで再生する。最初の4回はコードと表示をそろえ、再生のたびに同じ操作を行う。
3. Pattern Part の上段の **3** をダブルクリックし、3だけを表示して試聴。次に **1・2** を1回ずつクリックして全表示へ戻し、同じ入口で再生する。
4. 3文書で上の操作を行った後、Project を閉じ、同じ Producer プロセスで開き直す。凍結入力と一致する3文書をそれぞれ開き、全表示で先頭再生する。

![比較用に幅を広げた Producer](figures/var-replay-01-05-compare-window-0.jpg)

![MIDI を採るときだけ書き出しツールバーを追加](figures/var-replay-02-07-export-view-1.jpg)

![前回の3文書をコピーした PatternExtra](figures/var-replay-03-08-initial-project-path-1.jpg)

![Root・Type・Dest 用の3つの Segment](figures/var-replay-04-08-initial-expand-0.jpg)

## 赤い番号と MIDI

表の数字は再生中の赤い番号と MIDI キー。各セルは原版の MIDI にリンクする。各回とも3音、位置は **384・1920・3456 tick**。長さ280 tick、Velocity 88、チャンネル11。1回の中で3つの Note On は同じキーだった。1〜3に対応するキーは順に **60・64・67**。

| 条件 | 初回 | 2回目 | 3回目 | 4回目 | 3だけ | 全表示に戻す | Project 再読込 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Root | [1（60）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Root-01.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Root-02.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Root-03.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Root-04.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Root-solo3.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Root-restored.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Root-project-reopen.mid) |
| Type | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Type-01.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Type-02.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Type-03.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Type-04.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Type-solo3.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Type-restored.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Type-project-reopen.mid) |
| Dest | [1（60）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Dest-01.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Dest-02.mid) | [2（64）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Dest-03.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Dest-04.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Dest-solo3.mid) | [3（67）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Dest-restored.mid) | [1（60）](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/midi/Dest-project-reopen.mid) |

**全表示の4回** では Root が **1→2→2→3**、Type が **3→1→3→1**、Dest が **1→3→2→1**。コードと表示をそろえて先頭から再生しても、回によって出力が変わった。Dest はコードが変わる前の384 tickと、変更後の1920・3456 tickで、その回の番号に対応する同じキーを出力した。

**3だけを表示**した回は3条件とも赤い3で、キー67。1・2を押し直して全表示に戻した直後は **Root 2、Type 3、Dest 3**。書き出し後に Dest の Timeline を縦に送り、鍵盤表示の倍率と位置を調整して、全表示の3段、3だけの1段、全表示に戻った3段を同じ範囲で撮影した。 [青いノートの計測](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/displayed-notes.json)

**同じプロセスで Project を開き直した最初の再生**は、3条件とも赤い1、キー60。SGP は3文書とも前回の凍結入力と全バイト一致した。前回の初回・再試聴は Root が3→1、Type と Dest が2→1で、今回の4回とは異なる順序だった。観測した設定は **in random order、Reset オフ**。

### Root　R1C

![Root の S・b・#](figures/var-replay-05-10-root-grid-variation-choices-0.jpg)

![Root の Play は in random order](figures/var-replay-06-11-root-part-1.jpg)

![Root の Reset Variation Order on Play はオフ](figures/var-replay-07-11-root-pattern-tab-1.jpg)

![Root、開いた最初。赤い1、キー60](figures/var-replay-08-root-01-before-0.jpg)

![Root、再試聴2回目。赤い2、キー64](figures/var-replay-09-root-02-before-0.jpg)

![Root、再試聴3回目。赤い2、キー64](figures/var-replay-10-root-03-before-0.jpg)

![Root、再試聴4回目。赤い3、キー67](figures/var-replay-11-root-04-after-0.jpg)

![Root。番号3をダブルクリック](figures/var-replay-12-root-display-3-only-0.jpg)

![Root、3だけ表示。赤い3、キー67](figures/var-replay-13-root-solo3-before-0.jpg)

![Root。1・2を押して全表示に戻す](figures/var-replay-14-root-display-restored-0.jpg)

![Root、全表示に復帰。赤い2、キー64](figures/var-replay-15-root-restored-after-0.jpg)

![Root、Project 再読込後。赤い1、キー60](figures/var-replay-16-root-project-reopen-before-0.jpg)

### Type　T1Tri

![Type の tri・6.7・Com](figures/var-replay-17-14-type-grid-variation-choices-0.jpg)

![Type の Play は in random order](figures/var-replay-18-15-type-part-check-0-1.jpg)

![Type の Reset Variation Order on Play はオフ](figures/var-replay-19-15-type-pattern-tab-1.jpg)

![Type、開いた最初。赤い3、キー67](figures/var-replay-20-type-01-before-0.jpg)

![Type、再試聴2回目。赤い1、キー60](figures/var-replay-21-type-02-before-0.jpg)

![Type、再試聴3回目。赤い3、キー67](figures/var-replay-22-type-03-after-0.jpg)

![Type、再試聴4回目。赤い1、キー60](figures/var-replay-23-type-04-after-0.jpg)

![Type。番号3をダブルクリック](figures/var-replay-24-type-display-3-only-0.jpg)

![Type、3だけ表示。赤い3、キー67](figures/var-replay-25-type-solo3-before-0.jpg)

![Type。1・2を押して全表示に戻す](figures/var-replay-26-type-display-restored-0.jpg)

![Type、全表示に復帰。赤い3、キー67](figures/var-replay-27-type-restored-before-0.jpg)

![Type、Project 再読込後。赤い1、キー60](figures/var-replay-28-type-project-reopen-later-0.jpg)

### Dest　Z1FtoC

![Dest の → I・→ V・→ Oth](figures/var-replay-29-19-dest-grid-variation-choices-0.jpg)

![Dest の Play は in random order](figures/var-replay-30-20-dest-part-check-0-1.jpg)

![Dest の Reset Variation Order on Play はオフ](figures/var-replay-31-20-dest-pattern-tab-1.jpg)

![Dest、開いた最初。赤い1、キー60](figures/var-replay-32-dest-01-after-0.jpg)

![Dest、再試聴2回目。赤い3、キー67](figures/var-replay-33-dest-02-before-0.jpg)

![Dest、再試聴3回目。赤い2、キー64](figures/var-replay-34-dest-03-before-0.jpg)

![Dest、再試聴4回目。赤い1、キー60](figures/var-replay-35-dest-04-after-0.jpg)

![Dest。番号3をダブルクリック](figures/var-replay-36-dest-display-3-only-0.jpg)

![Dest、3だけ表示。赤い3、キー67](figures/var-replay-37-dest-solo3-before-0.jpg)

![Dest。1・2を押して全表示に戻す](figures/var-replay-38-dest-display-restored-0.jpg)

![Dest、全表示に復帰。赤い3、キー67](figures/var-replay-39-dest-restored-after-0.jpg)

![Dest、Project 再読込後。赤い1、キー60](figures/var-replay-40-dest-project-reopen-after-0.jpg)

### 停止後に確認した Dest のノート表示

![鍵盤の位置を送って、3段のノートを同時に表示](figures/var-replay-41-55-dest-all-notes-fitted-0.jpg)

![番号3をダブルクリックすると上段のノートだけ表示](figures/var-replay-42-56-dest-solo-view-fitted-0.jpg)

![1・2をクリックして3段のノートに戻す](figures/var-replay-43-59-dest-all-notes-restored-0.jpg)

## 作業の終了

書き出しツールバーを隠し、Project を閉じて、Tempo Modifier を開始時の x50% に戻した。Producer は同じ1プロセスで、元の最大化状態に戻した。View のチェックは Project Tree、Standard Toolbar、Status Bar、Transport Controls。

掲載画面 45 枚、MIDI 21 本。 [赤い番号の計測](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/frames.json) · [画像と元の撮影](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/published-figures.json) · [照合結果](../../../work/original-gui/SEG-14-variation-criteria-replay/20261115T143401878692Z/audit.json)

![同じプロセスで同じ Project のパスを指定](figures/var-replay-44-43-reopen-project-path-1.jpg)

![終了時の View は調査用4項目](figures/var-replay-45-96-final-view-1.jpg)
