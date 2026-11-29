# W98-14 Style・Pattern・Motif

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px、16ビット、96 DPI。本体と子窓を最大化。Project Tree、Standard Toolbar、Transport Controls、Status Barを表示。CDから独立した `C:\W98\W9814\QuickStart\` の5ファイルは原版で開く前にSHA-256を照合した。他ケースの同名Projectを閉じ、W9814のフルパスをProject Propertiesで確認した。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-14/2026-11-29/quickstart-guest-before.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-14-010〜017、090 | TreeからHeartlnd.stpを開く。Heartlandは4/4・112 BPM。Pattern 16行、Motif 4行。Bandsの5候補を開き、Electric Pianoを選ぶとDefaultはオフ。チェックを付けた後にUndoするとElectric Pianoの選択は残り、チェックが外れた。上段のAを選ぶとTransportの対象は `Heartlnd.stp: A`。ダブルクリックで複数Partを持つPattern子窓が開いた。 |
| W98-14-018〜022、091 | Part 6の見出しからAdd Pattern Part(s)。未使用PChannel 11でDisplay Existing PartRefは無効。Link To Existing Partの一覧でAの6を指定するとL6、L11と表示し、11に共有元の音符が現れた。 |
| W98-14-023〜027、092 | L11の音符と疑問符ボタンからVariation Choicesを開く。行選択ボタンで3行目が赤くなり、右クリックにEnable、Disable、IMA、DirectMusic。Disable後は3行目が網掛け。子窓を閉じるとPatternのVariation 3も暗くなった。 |
| W98-14-028〜033 | L11の右クリックからUnlink Part Reference。両方からLが消え、音符は表示されたまま。11へA4を追加し、F11でStart 1:2:2:0、Velocity 100を確認。Play From Startで位置線が進みVariation 1が赤くなった。Stop Immediatelyで再生ボタンが緑に戻った。 |
| W98-14-040〜047、093 | Treeのaccordionを選んでF11。Motifタブで1小節、Start 1:1:1:0。LoopタブでRepeats 0と無効なLoop Points。BoundaryはBeat、Quick Response。Treeから開いてPChannel 2を展開し、鍵盤とロールを採取。試聴は3.826秒後も継続し、赤いVariationは15から5に変わった。手動停止後にPlayボタンが復帰した。 |
| W98-14-050〜059 | この回でheartlandのStyle Trackを初めて開いたときはEmpty。F11の候補からDemoStyleを確定するとTempo 87・DemoMIDIBand1、Heartlandを確定するとTempo 112・Default1が入った。参照が空で表示された原因は未確認。Add New TracksでPattern Trackを追加し、外部Style行と同じSegmentに保持。内蔵の鍵盤ロールにC5を入れ、F11でStart 2:2:3:0を確認した。SegmentとStyleを保存した。 |
| W98-14-060〜064 | 同じProducerプロセスでProjectを開き直すと、内蔵PatternのC5、外部参照HeartlandとDefault Band、Pattern AのPart 11の追加音、無効なVariation 3が復元された。Projectを閉じてから原版を終了した際、WindowsがDmusprodの例外を表示した。例外画面を閉じてWindowsを通常終了し、停止中のFATから保存物を採った。 |

再生の確認はTransport、Variation、経過・位置表示まで。音声を録音・聴取していない。保存したHeartlnd.stpのPattern Aでは、PChannel 6が4ノート、11が5ノート。2つのPart GUIDは異なり、リンクフラグは双方0、Variation 3の保存値は双方0x8000だった。[保存SHA-256](../../local/evidence/win98-producer-screenshots/W98-14/2026-11-29/saved-files.sha256) · [Pattern PartのRIFF照合](../../local/evidence/win98-producer-screenshots/W98-14/2026-11-29/style-riff-verification.json)

## macOSで比較する箇所

WGUI-14-01でリンク前の無効ボタン、L付きのPart、解除後に音符が残る状態と、追加ノートが独立する対象を比べる。WGUI-14-03／04では行の赤選択、網掛け、有効化、横に続くFunctions／Root／Typeの表示を照合する。WGUI-14／15ではStyle一覧とDefaultのチェック、Motifの入口・Properties・試聴と停止、Segmentの外部Style確定後のTempo／Bandと内蔵Patternの所属を確認する。[WGUI-14](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-14-patternとvariation-choicesの編集) · [WGUI-15](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-15-和声variation選択style-seed) · [MacのStyle Designer](reconstruction-gui-style-designer-2026-11-12.md) · [MacのMotif](reconstruction-gui-motif-properties-2026-11-12.md)

## 証拠と次の操作

原図47点、詳細4点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-14/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-14/2026-11-29/`。サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-14/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-14/2026-11-29/archive.sha256)

次はW98-15。独立した `C:\W98\W9815\QuickStart\QuickStart.pro` を開き、File → NewでChordmapを作成する。Chord Path、パレット、Signpostの初期状態を採る。
