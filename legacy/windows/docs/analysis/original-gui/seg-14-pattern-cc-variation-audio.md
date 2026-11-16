# SEG-14　Pattern Part の Pitch Bend・Expression と Variation

[調査計画](README.md) · [リンク中の CC と Var Switch Point](seg-14-pattern-controls.md) · [Variation の単独試聴](seg-14-variation-order.md) · [試験素材](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/fixture.json) · [MIDI と録音の測定値](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/measurements.json) · [照合結果](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー1件。親と Segment ウィンドウを最大化した。全景1280×752 px、Properties 391×200 px。座標の原点は各画像の左上。青い光と黒い矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。MIDI 収録中は Wave/MIDI Export Toolbar を1段追加した。

## 共通ノートと2種類の曲線

前回の PatternExtra を専用コピーにした。**SegmentPattern** は Segment・Pattern・Part が各10小節、1/4、1拍4グリッド、100 BPM、試聴速度100%。PChannel 11 の1パートに Band0（Ocarina）と共通ノート1件。F11 の **Pattern Note Properties** に **C 5、Velocity 88、Fixed**、**Variations/Flags** に1〜4のチェックがある。開始は 1・1・3・0、終了は 10・1・3・0。MIDI ではキー60の Note On が384、Note Off が7296 ticksで、すべての試行で同じ。 [固定 SGP](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/inputs/PatternExtra/SegmentPattern.sgp) · [素材生成コード](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/prepare_pattern.py)

Variation 1〜4 の全ケースで、発音前の192クロックに短い **Instant** を2件置いた。Pitch Bend の中立値0と Expression の127。測定対象の Linear 曲線は1920〜3840クロック（1.500〜3.000秒）、時刻欄では 3・1・3・0 から 6・1・1・0。Pitch Bend は画面の0→6144（保存8,192→14,336）、所属は2と4。Expression は127→32、所属は3と4。両曲線の Enable Reset はオフ。合計4件の曲線レコードを保存した。

![最初の画面。Variation 1 の表示。C5 は鍵盤の表示範囲より下](figures/pat-audio-01-opened.jpg)
![鍵盤横のスクロールバー下側を押すと共通の青い斜線入り C5 が見える](figures/pat-audio-02-shared-note.jpg)
![C 5、Velocity 88、Playmode Fixed と時刻](figures/pat-audio-03-note-fields.jpg)
![Variations/Flags。1〜4にチェックのあるノート](figures/pat-audio-04-note-mask.jpg)
![Pitch Bend の Curve(s)。Linear、0から6144、開始と終了](figures/pat-audio-05-bend-properties.jpg)
![Pitch Bend の Variations。2・4にチェック](figures/pat-audio-06-bend-mask-original.jpg)

## 番号、画面の曲線、実際の再生

番号は Part の上段左。1〜4は読める数字、5〜32は網掛け。各番号をダブルクリックすると、選んだ番号に属するイベントが色付きで描かれた。共通ノートの横位置・長さは同じ。1では先頭の中立値の印、2では Pitch Bend の青い上り、3では Expression の青い下り、4では両方。Pitch Bend は中心線と上辺の間が青く、Expression は曲線からレーンの下端まで青い。書き出しバー表示時の番号1〜4の中心は概ね (289, 243)、(306, 243)、(323, 243)、(340, 243)。

最初に開いた状態で番号を押さず **Play From Start** を押した回は、長い曲線が見えないまま数字4が赤くなり、MIDI と音声に両曲線が出た。次に別の番号をダブルクリックして単独試聴し、数字1〜4それぞれが赤くなる回を採った。2をダブルクリックしてから3を1回クリックした回は画面に両曲線が出て、再生中の赤い数字は3。MIDI では Expression の Linear のみが出た。最初の表示マスクは1、2・3の保存マスクは 0x6。 [開いた直後の SGP](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/inputs/PatternExtra/SegmentPattern.sgp) · [同時表示2・3の SGP](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/saved/view-two-three.sgp) · [原版ヘルプの単独試聴](../../../../../work/analysis/help/htm/auditioningvariations.htm)

![ダブルクリックで1を単独表示。長い曲線が両方とも隠れる](figures/pat-audio-07-var-one.jpg)
![2を単独表示。Pitch Bend の上りが現れる](figures/pat-audio-08-var-two.jpg)
![3を単独表示。Expression の下りが現れる](figures/pat-audio-09-var-three.jpg)
![4を単独表示。Pitch Bend と Expression が見える](figures/pat-audio-10-var-four.jpg)
![初期表示を操作せずに再生。曲線は隠れ、数字4が赤](figures/pat-audio-11-open-playing-four.jpg)
![2・3を同時表示。両方の長い曲線が青い](figures/pat-audio-12-dual-two-three.jpg)
![2・3を表示した試行。数字3が赤く、MIDI は Expression の Linear](figures/pat-audio-13-dual-playing-three.jpg)

## MIDI 書き出しと録音

**View > Wave/MIDI Export Toolbar** で右側の **…** (288, 120) を押す。**Export to MIDI: Set Filename** で試行ごとの .mid の出力先を設定。隣の **Start or stop export to MIDI file** (310, 119) で待機させる。Windows のループバック録音も開始してから、Transport の **Play From Start** (174, 88) をクリックした。自然終了は赤い停止ボタンが緑に戻り、Offset が先頭に戻り、MIDI ファイル名欄が空になることで判定。数字が赤いまま残るフレームがあった。 初回の終了フレームは画像時点で Elapsed 6.011秒、Offset 0秒。アクセシビリティの採取時点は直前の Offset 5.924秒だった。

MIDI は768 ticks/拍、600,000 µs/拍。表のイベント数は MIDI チャンネル11の1920〜3840 ticksの範囲。全試行の192 ticksに中立値が1イベントずつあり、表の件数に含めていない。Linear の Pitch Bend は63イベント、Expression は33イベント。最初と最後の時刻は両Linearとも1920と3840 ticks。Pitch Bend の値は書き出し時点で8,192→14,336、Expression は127→32だった。

録音は既定の Windows 出力、48 kHz・32-bit float・ステレオ。C5 の発音を0.300秒に合わせ、左右平均波形を80 ms窓で分析した。表のレベルは、1を単独試聴した基準の同じ時刻の RMS に対する比。Pitch Bend だけの条件でも波形の変化に伴うレベル差があった。 [測定コード](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/measure_pattern.py) · [赤い番号の画素集計](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/red-variations.json)

| 操作 | 赤い番号 | PBend 件数 | CC11 件数 | 2.10秒 | 3.75秒 | MIDI / WAV |
| --- | --- | --- | --- | --- | --- | --- |
| 初期表示1のまま再生 | 4 | 63 | 33 | 269.4 Hz / −5.0 dB | 285.1 Hz / −26.9 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/var1.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/var1/output.wav) |
| 1を単独指定 | 1 | 0 | 0 | 261.6 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/var1-solo.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/var1-solo/output.wav) |
| 2を単独指定 | 2 | 63 | 0 | 269.7 Hz / 0.3 dB | 285.2 Hz / −2.9 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/var2-solo.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/var2-solo/output.wav) |
| 3を単独指定 | 3 | 0 | 33 | 261.4 Hz / −5.8 dB | 261.5 Hz / −23.9 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/var3-solo.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/var3-solo/output.wav) |
| 4を単独指定 | 4 | 63 | 33 | 269.5 Hz / −5.2 dB | 285.0 Hz / −26.9 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/var4-solo.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/var4-solo/output.wav) |
| 2・3を同時表示 | 3 | 0 | 33 | 261.5 Hz / −5.8 dB | 261.6 Hz / −24.0 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/dual23.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/dual23/output.wav) |
| 3に Pitch Bend を追加 | 3 | 63 | 33 | 269.5 Hz / −5.0 dB | 285.2 Hz / −26.9 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/var3-edited.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/var3-edited/output.wav) |
| 再読込直後の再生 | 3 | 63 | 33 | 269.5 Hz / −5.0 dB | 285.1 Hz / −26.8 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/var3-reopen-direct.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/var3-reopen-direct/output.wav) |
| 再読込して3を単独指定 | 3 | 63 | 33 | 269.6 Hz / −5.2 dB | 285.2 Hz / −26.9 dB | [MIDI](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/midi/var3-reopen-solo.mid) · [WAV](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audio/var3-reopen-solo/output.wav) |

![View の Wave/MIDI Export Toolbar。収録前は未チェック](figures/pat-audio-14-show-export-menu.jpg)
![書き出し用の段を追加。左が Wave、右が MIDI](figures/pat-audio-15-export-toolbar.jpg)
![Export to MIDI: Set Filename。ファイル種別は MIDI Files](figures/pat-audio-16-midi-filename.jpg)
![MIDI 名を入れて右端で待機。Transport は停止中](figures/pat-audio-17-midi-armed.jpg)
![赤い1と移動する位置線。共通ノートを再生中](figures/pat-audio-18-playing-one.jpg)
![赤い2。Pitch Bend が見え、位置線は曲線の開始付近](figures/pat-audio-19-playing-two-before.jpg)
![赤い2。右上がりの Pitch Bend の終端付近](figures/pat-audio-20-playing-two-during.jpg)
![赤い3。右下がりの Expression の終端付近](figures/pat-audio-21-playing-three-during.jpg)
![赤い4。位置線が上下の両曲線を通る](figures/pat-audio-22-playing-four-during.jpg)
![両曲線の終了後も同じ C5 が持続する区間](figures/pat-audio-23-playing-four-after.jpg)
![自然終了。Transport が緑、Offset 0、ファイル名が空](figures/pat-audio-24-midi-complete.jpg)
![初回の自然終了。数字4は赤のまま、Transport が緑で Offset は0](figures/pat-audio-25-initial-midi-complete.jpg)

## Pitch Bend の所属に3を追加

2・3を表示した状態で、Pitch Bend 曲線内 (532, 483) をクリックした。青い面が赤くなり枠の黒いハンドルが出る。F11 の **PBend Curve Properties > Variations** で3のチェック (106, 122) をオンにした。2・3・4にチェックが付き、曲線の開始・終了と値は同じ。ダブルクリックで3を単独表示すると、Pitch Bend も引き続き表示された。Ctrl+S で保存。 [編集後の SGP](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/saved/pitch-add-three.sgp)

元の3の試聴は約261.5 Hz、約−24 dB。所属追加後の3では、Pitch Bend の63イベントが増え、終盤の周波数が約285 Hzになった。増えた Pitch Bend の時刻と値は4の単独試聴と一致。Expression の MIDI 列は前後で一致。保存前後では、表示マスクと対象曲線の所属マスクが変わった。対象曲線の所属は 0xA から 0xE、Expression は 0xC、共通ノートと2件の Instant は 0xF だった。

Project を閉じて開き直すと両曲線が見え、Pitch Bend の F11 で2・3・4のチェックを確認できた。そのままの再生と、別の番号から再び3をダブルクリックした再生の両方で赤い3、同じ MIDI の Pitch Bend と Expression、同程度の音高・レベルを観測した。

![Pitch Bend を選択。赤い面と黒いハンドル](figures/pat-audio-26-pitch-selected.jpg)
![Variation 3 のチェックをオンにした直後](figures/pat-audio-27-check-three.jpg)
![チェックは2・3・4](figures/pat-audio-28-bend-mask-edited.jpg)
![3を単独表示。編集後は上りと下りの両方が残る](figures/pat-audio-29-var-three-edited.jpg)
![3の再生で両レーンを表示。録音でも両方の効果](figures/pat-audio-30-playing-three-edited.jpg)
![Project 再読込直後。保存した表示で両曲線が見える](figures/pat-audio-31-editor-reopened.jpg)
![再読込直後の再生。数字3が赤い](figures/pat-audio-32-playing-three-reopened.jpg)
![再読込後の Variations。2・3・4を確認](figures/pat-audio-33-bend-mask-reopened.jpg)
![再読込後に3を単独指定。MIDI と音声を再現](figures/pat-audio-34-playing-three-resoloed.jpg)

後続の試験で、2つの Pattern Part を別の PChannel と同じ PChannel に割り当て、曲線と発音を比較した。Output Status のソロも WAV・MIDI で照合した。 [複数の Pattern Part と PChannel ごとの発音](seg-14-pattern-multipart-audio.md)

## 保存値と終了時の状態

| 保存状態 | 画面表示のマスク | Pitch Bend の Linear の所属 |
| --- | ---: | ---: |
| [固定入力](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/inputs/PatternExtra/SegmentPattern.sgp) | 0x1 | 0xA |
| [2を表示](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/saved/view-two.sgp) | 0x2 | 0xA |
| [4を表示](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/saved/view-four.sgp) | 0x8 | 0xA |
| [2・3を表示](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/saved/view-two-three.sgp) | 0x6 | 0xA |
| [3を表示・Pitch Bend の所属追加](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/saved/pitch-add-three.sgp) | 0x4 | 0xE |

9回の画面・MIDI・WAV、4回の保存を照合した。再生中の赤い番号は3フレームずつ画面の数字領域から確認した。各 WAV の冒頭の discontinuity は最初の発音より前。Wave/MIDI Export Toolbar を隠し、最後の閉じる確認では、再読込後の選択操作だけを破棄した。Alternate Tempo は試験前の x50% に戻し、4項目表示で Project を閉じた原版コピー1件を確認した。複数の PChannel が鳴る状態での実音の差と、別プロセスでの今回の保存の確認は追試範囲。 [実行記録](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/run.json) · [画像対応表](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/published-figures.json) · [照合コード](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/audit_pattern.py) · [最後のウィンドウ一覧](../../../work/original-gui/SEG-14-pattern-cc-variation-audio/20261115T082126511Z/captures/final-windows.json)

![MIDI 書き出し段を隠した Segment](figures/pat-audio-35-compact-editor.jpg)
![最終確認。再読込後の選択だけを No All で破棄](figures/pat-audio-36-leave-saved.jpg)
![View のチェック4項目](figures/pat-audio-37-final-view.jpg)
![Project を閉じた原版。倍率表示は x50%](figures/pat-audio-38-final-idle.jpg)

