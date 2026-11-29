# W98-19 Transport・Secondary・Transition

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px、16ビット、96 DPI。本体と子窓を最大化。独立した `C:\W98\W9819\QuickStart\` の初期5ファイルはCDの入力に一致。heartlandは4/4、137 BPM、8小節、約96 px／小節。ケースのDemoMIDI.midはFile → Import File into Project → MIDIでDemoMIDI.sgpに変換した。試聴のもう一つの入力はHeartland Styleのaccordion Motif。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-19/2026-11-29/quickstart-guest-before.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-19-010〜018、090 | heartlandのLoopタブでRepeat 4を1にし、Music Timeの始点を2:1:1:0、終点を3:1:1:0に設定。Play From StartでElapsed約2.590秒、Offset 2.589秒の後、Elapsed 3.584秒に対しOffset 1.829秒へ折り返した。Elapsed 5.352秒ではOffset 3.599秒で小節3を通過。右の停止ボタンを押した直後は再生が続き、停止時は小節4の頭、Offset 5.254秒。 |
| W98-19-020〜030 | Secondary Toolbarの初期4枠と空の無効ボタンを表示し、スピンで2枠にした。生のMIDI行を開いた初回操作はWindows Media Playerへ移った。閉じ、ProducerのImport MIDIからDemoMIDI.sgpを作成した。accordionを開くと候補に2 Segmentと4 Motifが現れ、枠1にDemoMIDI、枠2にaccordionを指定した。枠1の右クリックでSecondary Segment Audition Optionsを開き、既定からBarlineへ変更した。 |
| W98-19-031〜034、091 | heartlandをPrimaryで再生し、枠1を要求すると直後に枠のコンボが無効色、ボタンが赤くなった。枠2を開始して両枠とPrimaryが赤になり、枠2だけを止めるとその枠が緑に戻った。枠1とPrimaryは赤のまま。Primaryを停止すると残りも緑になった。 |
| W98-19-040〜049、092 | Transitionの右クリックから、Use Segment’s Defaultの無効状態と、チェックを外した状態を採った。End of Segment Queue・Quick Responseを設定し、heartland再生中にTreeのDemoMIDI論理行を選んでTransitionを押した。要求後にコンボとテンポがDemoMIDI・87へ変わり、前面のheartlandは元の時間線と横追従を続けた。Elapsed 15.783秒でOffsetは0になり、DemoMIDIを開くとその再生位置が進んでいた。 |
| W98-19-050〜054 | DemoMIDIのルーラーで小節3付近を指定。Playは途中のOffsetから進み、Stop Immediatelyでボタンは緑に戻った。試行後にTransitionのUse Segment’s Defaultをオン、Secondaryを4枠と既定境界に戻して非表示。ループの変更を保存し、同じプロセスでProjectを開き直してRepeat 1と小節2〜3の範囲を確認した。 |

操作対象、ボタン状態、ElapsedとOffsetの画面で再生とキューを照合した。Secondaryの実際の発音開始時刻、Queueと切替先の音の連続性は録音していない。[保存SHA-256](../../local/evidence/win98-producer-screenshots/W98-19/2026-11-29/saved-files.sha256)

## macOSで比較する箇所

WGUI-12では先頭／現在位置、折り返しで進み続けるElapsedと戻るOffset、有限回数、Barline停止を照合する。Secondaryは枠の空と割当後、境界指定の有効状態、枠別の停止と一括停止を比較する。Transitionでは前面文書、コンボに出る宛先、Tempo表示、実際に進んでいる再生位置の切り替わる時点を記録する。[WGUI-12](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-12-transportループreset) · [MacのSecondary](reconstruction-gui-secondary-toolbar-2026-11-12.md) · [MacのPrimary Queue](reconstruction-gui-primary-queue-2026-11-12.md)

## 証拠と次の操作

原図39点、詳細3点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-19/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-19/2026-11-29/`。サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-19/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-19/2026-11-29/archive.sha256)

次はW98-20。独立した `C:\W98\W9820\QuickStart\QuickStart.pro` を開き、ViewでTransport Optionsを表示する。メトロノームとMIDI/Performance Optionsを確認し、出力と状態を観測できるSegmentを開く。
