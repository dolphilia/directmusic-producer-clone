# SEG-14　Pattern Part のコード変更、音域と Chord Level

[調査計画](README.md) · [音域と新規ノートの既定値](seg-14-pattern-part-defaults.md) · [Chord の鍵盤](seg-14-chord.md) · [比較素材](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/fixture.json) · [保存したノートとコード](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/versions.json) · [MIDI のイベント](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。全景1280×752 px、Properties 391×200 px。親子のウィンドウを最大化した。青い光と太い黒矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示し、MIDI 採取時は Wave/MIDI Export Toolbar を追加した。

## コードを変える3つの素材

前回の原版保存から、同じ7音を持つ **RangeWide、RangeNarrow、KeepPitch** を用意した。6小節、1/4・4グリッド、100 BPM、Variation 1、PChannel 11。第1小節は C、第3小節から G。Part の既定値は **Scale／Chord Level 3**。3つとも音域の自動設定はオフ。広い音域はキー0〜127、狭い音域は **B3〜B4（47〜59）**。今回追跡する第2小節のノート A は **Playmode: Default**、開始960 tick、もとの音高は C5。固定音4件と、第4・6小節の Default の2件も同時に採取した。 [素材の準備](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/prepare_range.py)

![RangeWide を開いた直後。C と G、Variation 1](figures/part-chord-level-01-03-wide-open-0.jpg)

![広い範囲、自動設定オフ、Scale、Chord Level 3](figures/part-chord-level-02-04-wide-bounds-part-1.jpg)

![B3〜B4、自動設定オフ、Scale、Chord Level 3](figures/part-chord-level-03-17-narrow-bounds-part-1.jpg)

## Keep Constant を選んで C を C♯ に上げる

1. Chord 行の第1小節を右クリックし、**Keep Constant > Functionality (F)** を選ぶ。見出しが **(F) Chords** に変わる。MIDI Notes を選ぶ対照では **(M)**。
2. 第1小節のコードを選んで **F11 > Chord/Scale**。ルートの上スピン（Properties 左上から69, 73）を1回押す。ルートは **1C → 1C♯**、名前は **M**。第3小節の 1GM はそのまま。
3. Properties を閉じ、ノート A の段を読む。**File > Save** で保存し、Wave/MIDI Export Toolbar で出力を待機させて **Play From Start**。Tempo Modifier は x100%。

Functionality の広い音域と狭い音域では、4レベルのコードルートが **0 → 1** へ変わり、スケールルートは0、構成音マスクは 0x91。2つの保存で7件のノートレコードはそれぞれ入力と全件一致した。ノート A の表示は C5 から D5 へ2段上がり、MIDI は **60 → 62**。比較画像の青いノートは y=399〜406 から **377〜384 px** へ22 px 移動した。音域 B3〜B4 の試行でも A の出力はキー62だった。

MIDI Notes の対照では、コードルートを同じように変更した。A の音高フィールドが **0x6000 → 0x5300** となり、画面位置と MIDI キーは C5／60 を保った。残り6音は、今回の4試行で時刻と MIDI キーが一致した。

| 第1コード | Low〜High（キー） | Keep Constant | A の保存値 | A の MIDI キー | 資料 |
| --- | --- | --- | --- | --- | --- |
| C、編集前 | 0〜127 | 初期状態 | 0x6000 | 60 | [入力](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/inputs/PatternExtra/RangeWide.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M01-wide-C.mid) |
| C♯、編集後 | 0〜127 | Functionality | 0x6000 | 62 | [保存](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/saved/14-wide-csharp-functionality.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M02-wide-Csharp-F.mid) |
| C♯、編集後 | 47〜59 | Functionality | 0x6000 | 62 | [保存](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/saved/23-narrow-csharp-functionality.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M03-narrow-Csharp-F.mid) |
| C♯、編集後 | 0〜127 | MIDI Notes | 0x5300 | 60 | [保存](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/saved/30-csharp-midi-notes.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M04-Csharp-MIDI-notes.mid) |

![Chord 行の右クリックメニュー](figures/part-chord-level-04-06-chord-context-menu-1.jpg)

![Keep Constant の MIDI Notes と Functionality](figures/part-chord-level-05-07-wide-keep-submenu-2.jpg)

![Functionality 選択後の (F) Chords](figures/part-chord-level-06-08-wide-keep-functionality-0.jpg)

![View から Wave/MIDI Export Toolbar を追加](figures/part-chord-level-07-10-midi-toolbar-view-menu-1.jpg)

![編集前の 1C と4レベルの鍵盤](figures/part-chord-level-08-11-wide-chord-before-chord-scale-1.jpg)

![C の基準出力。ノート A は C5](figures/part-chord-level-09-m01-wide-c-before-0.jpg)

![上スピン1回で 1C♯。名前は M](figures/part-chord-level-10-12-wide-root-csharp-1.jpg)

![C♯、広い音域。A は2段上](figures/part-chord-level-11-13-wide-editor-after-root-0.jpg)

![File メニューの Save RangeWide.sgp](figures/part-chord-level-12-14-wide-csharp-functionality-file-menu-1.jpg)

![C♯、広い音域の MIDI 採取](figures/part-chord-level-13-m02-wide-csharp-f-before-0.jpg)

![狭い音域でも Functionality を選択](figures/part-chord-level-14-19-narrow-keep-submenu-2.jpg)

![狭い音域の素材で C♯ を指定](figures/part-chord-level-15-21-narrow-root-csharp-1.jpg)

![狭い音域でも A は2段上](figures/part-chord-level-16-22-narrow-editor-after-root-0.jpg)

![C♯、狭い音域の MIDI 採取](figures/part-chord-level-17-m03-narrow-csharp-f-before-0.jpg)

![対照素材で MIDI Notes を選択](figures/part-chord-level-18-26-keep-midi-notes-submenu-2.jpg)

![MIDI Notes の対照でも C♯ を指定](figures/part-chord-level-19-28-pitch-root-csharp-1.jpg)

![(M) Chords。A は C5 の段](figures/part-chord-level-20-29-keep-pitch-editor-after-root-0.jpg)

![MIDI Notes の対照で先頭再生](figures/part-chord-level-21-m04-csharp-midi-notes-before-0.jpg)

## Level 3 の構成音だけを変更して Part の Chord Level を切り替える

別素材 **LevelTest** の Part は **Chord/Scale／Chord Level 1**、広い音域。第2小節の C メジャーが有効な位置に **E5** を入れた。ノートの Note(s) は Default。Chord/Scale の左側に上から Level 4、3、2、1 の鍵盤が並ぶ。

**Keep Constant > Functionality** を選んで第1小節の Chord/Scale を開く。上から2段目の左鍵盤で E（64, 139）をクリックして外し、E♭（59, 123）をクリックして加えた。座標は Properties 左上が原点。第1小節の Level 3 の構成音マスクが **0x91 → 0x89**（C・E♭・G）。Level 1・2・4 は C・E・G のまま。4レベルともルート0とスケール設定を維持した。右鍵盤の Level 3 では、スケール外のコード音 E♭ が青い。タイムラインの名前は **1CM** のまま。 [原版ヘルプの Chord/Scale タブ](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/chordscaletab.htm)

この状態で **F11 > Part > Chord Level** を **1 → 3** へ変更すると、PartRef の保存値は **0 → 2**。1152 tick の E5 は、画面の位置と MIDI キー64を維持した。ノートの音高フィールドは **0x6100 → 0x6101**、Playmode は Default。ほかの5件のノートレコードは同じ。

ノートのレコードとコードを同じに保つ対照も作った。Project を閉じ、[この時点の原版保存](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/saved/43-level-three-minor-part-one.sgp)から、識別子と名前を振り直した **LevelOnly1** と **LevelOnly3** を用意した。PartRef の Chord Level の指定を変え、6音とコードはバイト単位で同じにした。Level 1 の E5 はキー64、Level 3 の **E♭5** はキー63。Level 3 の青いノートは Level 1 より1段（11 px）下。Note(s) にも **E♭ 5／Default** と表示される。いずれも開始1152 tick、Velocity 100、長さ191 tickで、残り5音の MIDI は同じ。 [対照素材の作り方](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/prepare_level_controls.py)

| 採取時点 | Part の Chord Level | 対象音の保存値 | MIDI キー | 資料 |
| --- | --- | --- | --- | --- |
| 構成音変更後の LevelTest | 1 | 0x6100 | 64 | [SGP](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/saved/43-level-three-minor-part-one.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M05-level-one.mid) |
| 画面で Level 3 に切替 | 3 | 0x6101 | 64 | [SGP](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/saved/47-level-three-part-three.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M06-level-three.mid) |
| ノートを固定した対照 | 1 | 0x6100 | 64 | [SGP](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/inputs/PatternExtra/LevelOnly1.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M07-frozen-notes-level-one.mid) |
| ノートを固定した対照 | 3 | 0x6100 | 63 | [SGP](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/inputs/PatternExtra/LevelOnly3.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M08-frozen-notes-level-three.mid) |
| LevelTest を再読込 | 3 | 0x6101 | 64 | [SGP](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/saved/47-level-three-part-three.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/midi/M09-native-level-three-reopened.mid) |

![LevelTest の初期値。Chord/Scale、Chord Level 1](figures/part-chord-level-22-33-level-one-initial-part-1.jpg)

![第2小節の E5 の行にカーソルを置いた状態](figures/part-chord-level-23-34-on-e5-cursor-0.jpg)

![第2小節の第3グリッドに E5 を挿入](figures/part-chord-level-24-34-on-e5-insert-0.jpg)

![挿入直後の E5、Velocity 100、Playmode Default](figures/part-chord-level-25-35-inserted-e5-properties-1.jpg)

![Chord/Scale の4レベル。左はコード、右はスケール](figures/part-chord-level-26-38-level-keys-before-chord-scale-1.jpg)

![左鍵盤の Level 3 で E を外す](figures/part-chord-level-27-39-level-three-remove-e-1.jpg)

![左鍵盤の Level 3 で E♭ を加える](figures/part-chord-level-28-40-level-three-add-e-flat-1.jpg)

![Level 3 の E♭。左で赤、右で青](figures/part-chord-level-29-41-level-three-keyboard-result-1.jpg)

![Level 3 の構成音を変えたあとも、Part が Level 1 の画面は E5](figures/part-chord-level-30-42-close-level-keys-0.jpg)

![Part が Level 1 の MIDI 採取](figures/part-chord-level-31-m05-level-one-before-0.jpg)

![Part の Chord Level の選択肢](figures/part-chord-level-32-44-change-part-to-three-level-list-2.jpg)

![Part で Chord Level 3 を選択](figures/part-chord-level-33-44-change-part-to-three-level-value-1.jpg)

![画面で Chord Level を切り替えた直後。E5 の段を維持](figures/part-chord-level-34-46-level-three-roll-0.jpg)

![画面から Level 3 にした素材の MIDI 採取](figures/part-chord-level-35-m06-level-three-before-0.jpg)

![画面で切り替えたあとも Note(s) は E5、Default](figures/part-chord-level-36-48-level-three-existing-e5-open-1.jpg)

![同一のノートを持つ対照の Level 1](figures/part-chord-level-37-54-part-level-one-part-1.jpg)

![Level 1 の対照。E5 の段](figures/part-chord-level-38-m07-frozen-notes-level-one-before-0.jpg)

![同一のノートを持つ対照の Level 3](figures/part-chord-level-39-59-part-level-three-part-1.jpg)

![Level 3 の対照。対象の青いノートが1段下](figures/part-chord-level-40-61-level-only-three-roll-0.jpg)

![Level 3 の対照の Note(s)。E♭5、Default](figures/part-chord-level-41-62-level-only-three-note-open-1.jpg)

![Level 3 の対照の MIDI 採取](figures/part-chord-level-42-m08-frozen-notes-level-three-before-0.jpg)

## 保存と再読込

最初の Project を閉じ、対照素材の追加後に同じ Project を開き直した。同じ Producer プロセスで **LevelTest** を開き、Part タブの **Chord Level 3** と、第1小節の Chord/Scale 左右の鍵盤で **Level 3 の E♭** を確認した。先頭から再生した MIDI は切り替え直後と同じ6音で、対象はキー64。作業フォルダーの設計ファイルは、表に対応する最後の原版保存と一致した。

今回の出力は内蔵 Pattern の先頭再生で採取した。異なる転回許可や外部 Style から生成する場合は追試に残る。 [ピアノロールの画素位置](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/roll-positions.json)

![対照素材を加える前に File から Project を閉じる](figures/part-chord-level-43-51-close-before-controls-file-1.jpg)

![同じ Project を開き直したあとの LevelTest](figures/part-chord-level-44-65-readback-level-test-open-0.jpg)

![再読込後の Part タブ。Chord Level 3](figures/part-chord-level-45-66-readback-part-part-1.jpg)

![再読込後の第1小節。Level 3 の E♭](figures/part-chord-level-46-68-readback-chord-chord-scale-1.jpg)

![再読込後の MIDI 採取](figures/part-chord-level-47-m09-native-level-three-reopened-before-0.jpg)

掲載画面 49 枚、原版保存 6 点、MIDI 9 本。撮影時刻と画像、コードの4レベル、PartRef、ノートの記録、MIDI を照合した。終了時は Producer 1プロセス、Project を閉じ、View は調査用の4項目、Tempo Modifier は開始時の x50%。 [元画像の対応](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/published-figures.json) · [照合](../../../work/original-gui/SEG-14-pattern-chord-range/20261115T105921981Z/audit.json)

![調査に使う4項目だけチェックした View](figures/part-chord-level-48-93-final-view-1.jpg)

![Project を閉じ、Tempo Modifier を x50% に戻した状態](figures/part-chord-level-49-95-final-idle-0.jpg)
