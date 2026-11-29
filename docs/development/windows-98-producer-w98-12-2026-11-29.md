# W98-12 時刻付きトラック

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px、16ビット、96 DPI。本体とSegment子窓を最大化。Project Tree、Standard Toolbar、Transport Controls、Status Barを表示。CDから独立した `C:\W98\W9812\QuickStart\` へ5ファイルを複製し、原版で開く前に全件のSHA-256を照合した。heartlandは4/4、137 BPM、約96 px／小節。Windows MediaのCHIMES.WAVを同じ作業コピーに複製し、波形素材として使った。[CDの入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-12/2026-11-29/quickstart-source.sha256) · [試験前のコピー](../../local/evidence/win98-producer-screenshots/W98-12/2026-11-29/quickstart-guest-before.sha256) · [CHIMESの来歴とSHA-256](../../local/evidence/win98-producer-screenshots/W98-12/2026-11-29/chimes-input.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-12-010〜018 | heartlandを開き、既存のChord 2DM、CommandのGroove 87、Style Heartland、Band Defaultを選択してF11。W98-08のAdd New Tracks一覧に照らしてChordMap、Lyric、Marker、Mute、Parameter Control、Pattern、Script、Segment Trigger、Signpost、Waveを同時選択して追加。展開と折りたたみを撮影した。 |
| W98-12-020〜029 | Lyric小節2の空セルでInsert、Cue12をタイプしてTab。Markerは小節3の上下段へInsertし、上段Play Markerと下段Enter Switch Pointを選択。Muteは小節2のPChannel 2を押してXを表示し、右クリックで有効・無効の操作を確認した。 |
| W98-12-030〜036 | SignpostにGroup FとCadenceを設定するとタイムラインに ^F が現れた。ChordMapの空参照を選択し、候補が空であることを確認。File > NewでChordmap1を作成すると小節1の候補に QuickStart: Chordmap1 Major が追加された。 |
| W98-12-040〜048 | Segment Triggerの空項目を挿入し、StyleからHeartland、Motifからaccordionを選択。SecondaryとImmediateが表示された。内蔵Patternを展開してC5を入力し、NoteとPartのPropertiesを開いた。 |
| W98-12-050〜058 | CHIMES.WAVをInsert Files into Projectで取り込み、TreeのWaveオブジェクトからWave Partの小節2へドラッグ。保持中と解放後を採取した。F11で参照とサンプル数、Variationを確認。Start Barを2から3へ変更すると配置が移動し、Undo後の再描画で小節2に戻った。 |
| W98-12-060〜069 | Script1に変数CueValueとRoutine Cue12を入力。既定AudioVBScriptでRefreshしてもこの入力ではRoutine欄が空だった。Script PropertiesでVBScriptに切り替えるとRoutineと変数が現れた。Cue12の手動実行で変数は12。TimelineのScript候補からScript1を選び、RoutineにCue12、配送にAt Time Stampを設定した。 |
| W98-12-070〜081 | 空のParameter ControlでAdd New Parameter。既定のSegment AudioPathには対象がなくOK無効。Performanceのactive audiopathでWavesReverbのInGainを選択して展開。Draw Curveの押下中は点描枠、解放後は赤いSine曲線とハンドル。専用F11はStart 2:1:4:32、End 3:1:4:32、値−54.000→−10.800。 |
| W98-12-082〜084 | Project保存操作でScriptとSegmentの更新確認が出たため保存を選択した。原版を終了し、Windowsの通常終了後に停止したFAT32を読み取り専用で開いて9ファイルを採取した。 |
| W98-12-085〜086 | WindowsとProducerを再起動し、heartlandを開いた。ChordMap、Signpost、accordion、Wave、Mute、Cue12のScriptとLyric、InGain曲線の再表示を確認した。 |

別ProjectのW98-18で、Message Windowを開いた状態から手動とTimeline配送を確認した。この回の個別移動はWaveで観測。W98-22ではChordMap、Signpost、Lyric、Marker、Mute、Trigger、Script、Parameter、W98-22-TではChord、Groove、Style、Band、Patternの移動、取消し、その操作が成立しない状態を追加した。[W98-18 Script](windows-98-producer-w98-18-2026-11-29.md) · [W98-22 時刻付きイベントの追試](windows-98-producer-w98-22-2026-11-29.md) · [W98-22-T 残り5ストリップ](windows-98-producer-w98-22-t-2026-11-29.md) · [保存した9ファイルのSHA-256](../../local/evidence/win98-producer-screenshots/W98-12/2026-11-29/saved-files.sha256)

## macOSで比較する箇所

WGUI-10-02・10-03で名前列の切れ方と行順、WGUI-11-07と12-07で上下Markerの色・時刻・選択連動、WGUI-13-02でWaveの保持中と解放後のLayer、WGUI-14・15で内蔵Patternの役割とStyle／ChordMapの候補を照合する。WGUI-16ではTriggerのMode／Boundary、ScriptとRoutineの依存、空のStageでOKが無効になる条件、WavesReverbの選択とInGain曲線を同じ入力で確認する。[WGUIの作業順と受入](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#3-作業順原版資料ケース別受入) · [MacのMarkerとMute](reconstruction-gui-marker-mute-2026-11-12.md) · [Macの時刻付きイベント](reconstruction-gui-timed-events-2026-11-12.md) · [MacのParameter Control](reconstruction-gui-parameter-2026-11-12.md)

## 証拠と次の操作

原図71点、詳細5点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-12/2026-11-29/`、保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-12/2026-11-29/`。サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-12/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-12/2026-11-29/archive.sha256)

次はW98-13。独立したQuickStartを開き、Heartland StyleのBand Defaultを開いてPChannel表と鍵盤の通常状態から採る。
