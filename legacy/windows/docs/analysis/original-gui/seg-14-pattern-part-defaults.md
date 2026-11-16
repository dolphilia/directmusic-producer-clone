# SEG-14　Pattern Part の音域と新規ノートの既定値

[調査計画](README.md) · [Part タブ下部の候補](seg-14-pattern-controls.md#別プロセスでの復元と-part-タブ下部) · [Play とループ](seg-14-variation-play-modes.md) · [コード変更、音域と Chord Level](seg-14-pattern-chord-range.md) · [素材](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/fixture.json) · [保存値](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/states.json) · [MIDI のイベント](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/audio.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。親子のウィンドウを最大化。全景1280×752 px、Properties 391×200 px。青い光と太い黒矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。MIDI の採取時に Wave/MIDI Export Toolbar を表示した。

## 素材と Part タブへの入口

6小節、1/4、4グリッド、100 BPM。内蔵 Pattern の PChannel 11 に1 Part、Variation 1 だけを有効・表示にした。Chord Track は第1小節が C メジャー、第3小節から G メジャー。各コードの4つのレベルは同じルート・構成音。既存ノート4件はキー60と72を各2件、Playmode は **Fixed**。CC と Var Switch Point は空。 [初期 Segment](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/inputs/PatternExtra/PartOptions.sgp) · [準備手順](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/prepare_defaults.py)

Pattern Part のヘッダーをクリックし **F11 > Part**。左の **Inversion Boundaries** に自動設定のチェックと **Low／High**。右下の **Default Play Mode** と **Chord Level** は固定高の下端付近にあり、表示されている矢印から一覧を開ける。撮影時の画面でヘッダーは (223, 215)、書き出し用ツールバー表示時は (223, 245)。ダイアログ自身の座標では Play Mode の矢印が (368, 174)、Chord Level が (369, 191)。

![C メジャーから G メジャー、1 Part と既存4音](figures/part-default-01-05-part-initial-0.jpg)

![Part タブ。初期の境界、Chord/Scale と Chord Level 1](figures/part-default-02-13-initial-part-part-1.jpg)

![Default Play Mode の全候補](figures/part-default-03-14-default-play-menu-2.jpg)

## 既存ノートと挿入後の Playmode

1. 初期の既存ノートを選び、**F11 > Note(s)** で **Playmode: Fixed** を確認。
2. 第2小節の C5 行 (352, 373) をクリックして **Insert**。これを A とする。F11 を押すと、**Pattern Note Properties** の **Playmode** は **Default**。
3. Part タブで Default Play Mode を **Chord/Scale → Scale**。**File > Save PartOptions.sgp** の後、A を選び直して表示を確認。第4小節 (471, 373) の C5 行で **Insert**。これを B とする。
4. Part タブで **Chord Level 1 → Chord Level 3**。保存後に第6小節 (587, 373) の C5 行へ C を挿入。同じ Note(s) タブで挿入時の値を確認した。

A・B・C の MIDI Note はいずれも C5。Note(s) の Playmode は **Default**、Velocity 100、開始はそれぞれ **2:1:2:0／4:1:2:0／6:1:2:0**、長さは191 tick。既存の4音では **Fixed** の指定が保たれた。Part の Chord/Scale → Scale の保存では、A のノートレコードは前の保存と同じ。Chord Level 1 → 3 の保存では、PartRef の該当バイトが **0 → 2** になり、挿入済みのレコードは同じだった。

Part の Default Play Mode を **Fixed** にすると、その下の候補は **Absolute、to Key、to Chord Root** に変わった。Scale へ戻すと **Chord Level 3** が再表示された。固定の3方式では A・B・C の Playmode 指定は Default のまま、音高フィールドの値が下表のように切り替わった。Scale へ戻した保存では7音のレコードが切り替え前と一致した。 [原版ヘルプの Note(s) タブ](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/notestab.htm)

| Part の表示 | Part の Play バイト | A／B／C の音高フィールド |
| --- | ---: | --- |
| Scale、Chord Level 3 | 0x06 | 0x6000／0x5110／0x5110 |
| Fixed、Absolute | 0x00 | 60／60／60 |
| Fixed、to Chord Root | 0x02 | 60／53／53 |
| Fixed、to Key | 0x01 | 60／60／60 |
| Scale に戻す | 0x06 | 0x6000／0x5110／0x5110 |

![既存ノート。Note(s) の Playmode は Fixed](figures/part-default-04-06-original-fixed-note-open-1.jpg)

![第2小節の C5 行で Insert した直後](figures/part-default-05-09-note-a-insert-0.jpg)

![新規の A は Default](figures/part-default-06-10-note-a-properties-1.jpg)

![Part の既定を Scale に変更](figures/part-default-07-15-default-scale-1.jpg)

![変更前に挿入した A の Playmode は引き続き Default](figures/part-default-08-18-original-a-after-scale-open-1.jpg)

![第4小節に新規ノート B](figures/part-default-09-20-note-b-scale-insert-0.jpg)

![Scale にしたあとも新規の B は Default](figures/part-default-10-21-note-b-properties-1.jpg)

![Chord Level の候補](figures/part-default-11-25-chord-level-list-2.jpg)

![Chord Level 3 を選択](figures/part-default-12-26-chord-level-three-1.jpg)

![第6小節に新規ノート C](figures/part-default-13-29-note-c-level-three-insert-0.jpg)

![Chord Level 3 で挿入した C も Default](figures/part-default-14-30-note-c-properties-1.jpg)

![Fixed にすると下段は Absolute](figures/part-default-15-55-fixed-visible-1.jpg)

![Fixed に変更したあとの A。C5、Playmode は Default](figures/part-default-16-58-note-a-under-fixed-open-1.jpg)

![Fixed の下段の3候補](figures/part-default-17-61-fixed-second-dropdown-2.jpg)

![Fixed の to Chord Root](figures/part-default-18-62-fixed-to-chord-root-1.jpg)

![Fixed の to Key](figures/part-default-19-66-fixed-to-key-select-1.jpg)

![Scale に戻すと Chord Level 3 を再表示](figures/part-default-20-72-restored-scale-and-level-1.jpg)

## Inversion Boundaries の自動計算と手入力

**Set automatically based on existing notes**（24, 108）をオンにすると、初期の **C0／G10** から **B4／C♯6** に変わり、Low・High の欄とスピンは灰色。High の下スピンをクリックしても表示は同じだった。既存の表示音域 C5〜C6 の両端から、それぞれ半音外側。第4小節 (500, 395) に **B♭4** を挿入すると Low は **A4** まで下がった。ノートを選び Delete で消すと **B4** に戻った。High はどの保存でも73（C♯6）。

自動設定をオフにした直後も B4／C♯6 が表示され、スピンが使える。下スピン（Low は108, 132、High は215, 132）は1クリックで半音。Low を **C4** まで下げた後で High を **B4** まで下げると、High とともに Low も **B3** へ変わった。次に Low の上スピン（108, 124）を1回押すと、**C4／C5**。そのあと High の下スピン1回で **B3／B4** に戻った。両方向で2つの値が同じ操作の直後に更新され、保存値でも12半音の差を確認した。 [原版ヘルプの Inversion Boundaries](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/inversionboundaries.htm)

![自動設定。B4〜C♯6。Low・High は灰色](figures/part-default-21-35-auto-initial-1.jpg)

![自動設定中の High スピンへのクリック。値は同じ](figures/part-default-22-36-autorange-disabled-high-spin-1.jpg)

![第4小節に低い音を挿入](figures/part-default-23-39-low-note-insert-0.jpg)

![追加した音は B♭4](figures/part-default-24-40-low-note-properties-1.jpg)

![追加後は A4〜C♯6](figures/part-default-25-43-auto-after-insert-1.jpg)

![追加音を Delete で削除した状態](figures/part-default-26-47-delete-temporary-low-0.jpg)

![削除後は B4〜C♯6](figures/part-default-27-48-auto-after-delete-part-1.jpg)

![自動設定オフ直後。スピンが有効](figures/part-default-28-77-manual-now-1.jpg)

![Low の下スピン1回で A♯／B♭4](figures/part-default-29-78-low-down-one-1.jpg)

![High の下スピン1回で C6](figures/part-default-30-79-high-down-one-1.jpg)

![Low を C4 まで下げた時点。High は C6](figures/part-default-31-80-low-to-c4-1.jpg)

![High を B4 まで下げた直後。Low も B3](figures/part-default-32-81-high-to-b4-1.jpg)

![同じ文書の Part タブを開き直した状態](figures/part-default-33-86-manual-opened-again-1.jpg)

![Low の上スピン1回で C4。High は C5](figures/part-default-34-88-live-low-c4-1.jpg)

![保存して Part ウィンドウを開き直した C4〜C5](figures/part-default-35-90-after-low-up-reopen-part-1.jpg)

![High の下スピン1回で B4。Low は B3](figures/part-default-36-92-live-restored-high-1.jpg)

## MIDI で照合した発音

Tempo Modifier を x100% にして、MIDI の出力先指定、書き出し待機、Transport の **Play From Start** で採取。出力は PChannel 11。Scale の自動音域、Fixed の3方式、Scale の手動音域で、7音の開始・長さ・キー・Velocity が一致した。この素材の手動音域 **B3〜B4** でも、C5・C6 のノートはキー60・72で出力された。コードのレベル間で構成音を変えた場合と、ノート挿入後にコードを変更して実際に移調する場合は追試に残る。

各行は **384／768／960／1920／2496／3456／4032 tick** の順。960、2496、4032 tick が新規ノート A・B・C。

| 入力条件 | Note On のキー | 出力 |
| --- | --- | --- |
| Scale、自動 | 60／72／60／60／60／72／60 | [MIDI](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/midi/M01-scale-auto.mid) |
| Fixed ／ Absolute、自動 | 60／72／60／60／60／72／60 | [MIDI](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/midi/M02-fixed-auto.mid) |
| Fixed ／ to Chord Root、自動 | 60／72／60／60／60／72／60 | [MIDI](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/midi/M03-fixed-to-chord-root.mid) |
| Fixed ／ to Key、自動 | 60／72／60／60／60／72／60 | [MIDI](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/midi/M04-fixed-to-key.mid) |
| Scale、手動 B3〜B4 | 60／72／60／60／60／72／60 | [MIDI](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/midi/M05-scale-manual.mid) |
| Scale、Project を開き直した後 | 60／72／60／60／60／72／60 | [MIDI](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/midi/M06-scale-manual-reopened.mid) |

![MIDI 書き出し用のツールバーを追加](figures/part-default-37-52-midi-toolbar-on-shown-0.jpg)

![Scale、自動音域で再生中](figures/part-default-38-m01-scale-auto-before-0.jpg)

![Fixed ／ Absolute で再生中](figures/part-default-39-m02-fixed-auto-before-0.jpg)

![Fixed ／ to Chord Root で再生中](figures/part-default-40-m03-fixed-to-chord-root-before-0.jpg)

![Fixed ／ to Key で再生中](figures/part-default-41-m04-fixed-to-key-before-0.jpg)

![手動音域 B3〜B4 で再生中](figures/part-default-42-m05-scale-manual-later-0.jpg)

## 保存と Project 再読込

同じ Producer プロセスで **File > Close Project PatternExtra** を実行し、同じ Project を開き直した。Part タブは自動設定オフ、Low **B3**、High **B4**、Default Play Mode **Scale**、**Chord Level 3**。新規の B は Default、最初の既存音は Fixed。保存した設計ファイルとディスク上の作業ファイルは全バイト一致し、再読込後のMIDIも同じ7音だった。

| 保存時点 | 既定の Play Mode | 保存された Chord Level | 自動 | Low〜High（キー） | ノート数 |
| --- | --- | --- | --- | --- | --- |
| [既存4音](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/08-before-edit.sgp) | Chord/Scale | 1 | オフ | 0〜127 | 4 |
| [A の挿入](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/12-insert-with-initial-default.sgp) | Chord/Scale | 1 | オフ | 0〜127 | 5 |
| [Scale を選択](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/17-scale-before-new-note.sgp) | Scale | 1 | オフ | 0〜127 | 5 |
| [B の挿入](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/23-insert-with-scale.sgp) | Scale | 1 | オフ | 0〜127 | 6 |
| [Chord Level 3 を選択](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/28-level-three-before-insert.sgp) | Scale | 3 | オフ | 0〜127 | 6 |
| [C の挿入](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/32-insert-with-level-three.sgp) | Scale | 3 | オフ | 0〜127 | 7 |
| [自動設定オン](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/38-auto-initial.sgp) | Scale | 3 | オン | 59〜73 | 7 |
| [B♭4 を挿入](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/45-auto-with-low-note.sgp) | Scale | 3 | オン | 57〜73 | 8 |
| [B♭4 を削除](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/50-auto-after-delete.sgp) | Scale | 3 | オン | 59〜73 | 7 |
| [既定を Fixed に変更](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/57-fixed-default.sgp) | Fixed ／ Absolute | 3 | オン | 59〜73 | 7 |
| [to Chord Root を指定](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/64-fixed-to-chord-root.sgp) | Fixed ／ to Chord Root | 3 | オン | 59〜73 | 7 |
| [to Key を指定](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/68-fixed-to-key.sgp) | Fixed ／ to Key | 3 | オン | 59〜73 | 7 |
| [Scale に復帰](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/74-scale-restored.sgp) | Scale | 3 | オン | 59〜73 | 7 |
| [手動で High を B4 まで下げる](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/84-scale-manual-narrow.sgp) | Scale | 3 | オフ | 47〜59 | 7 |
| [Low を C4 へ上げる](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/89-low-up-at-one-octave.sgp) | Scale | 3 | オフ | 48〜60 | 7 |
| [High を B4 へ下げる](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/saved/94-manual-final.sgp) | Scale | 3 | オフ | 47〜59 | 7 |

![File > Save PartOptions.sgp](figures/part-default-43-94-manual-final-file-menu-1.jpg)

![Project 再読込後の範囲、Scale、Chord Level 3](figures/part-default-44-101-reopened-manual-range-1.jpg)

![再読込した新規ノート B の Default](figures/part-default-45-103-reopened-default-note-open-1.jpg)

![再読込した既存ノートの Fixed](figures/part-default-46-105-reopened-explicit-fixed-open-1.jpg)

![再読込後の書き出し](figures/part-default-47-m06-scale-manual-reopened-before-0.jpg)

掲載画面 49 枚、保存 SGP 16 点、MIDI 6 本。操作時刻、保存した Part と PartRef、ノート、画面の元画像を照合した。終了時は Producer 1プロセスで応答中。Project を閉じ、View は4項目、Tempo Modifier は開始時の x50% に戻した。 [照合結果](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/audit.json) · [画像の対応表](../../../work/original-gui/SEG-14-pattern-part-defaults/20261115T103500790Z/published-figures.json)

![終了時に表示した4項目](figures/part-default-48-113-final-view-1.jpg)

![Project を閉じ、x50% に戻した Producer](figures/part-default-49-115-final-idle-0.jpg)
