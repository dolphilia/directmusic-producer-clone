# W98-11 CCレーンと2文書のClipboard

2026-11-29 JST。Windows 98 SEのDirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。本体最大化。W98-05の保存物と一致する `C:\W98\W9811\UI98Cases\` を使い、W98-10の編集から独立したDemoMIDIとCaseCopyを開いた。表示はProject Tree、Standard Toolbar、Transport Controls、Status Bar。4/4、約96 px／小節、停止中。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-11/2026-11-29/input-files.sha256) · [素材の来歴](windows-98-producer-w98-05-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-11-010〜015 | DemoMIDIのPart 4を開き、No CC Tracksを右クリック。Add New CC Trackは有効、Draw Curveは無効。追加画面の既定はPBend - create。PBendを確定したときは折りたたみ要約PB、右端を押すと約82 px高のレーンになった。 |
| W98-11-020〜030、090 | PBendの空セルでDraw Curve。保持中の点描枠、解放後のSine曲線とハンドル、F11のPropertiesを採取。初回は204→6143。ResetでEnable Resetを外すと時刻と値が無効になり、オンに戻した。TypeをLinearに変更。右上ハンドルを右下へ引くと候補枠が伸び、解放後の終点値は3685になった。 |
| W98-11-040〜048、091 | 右クリックで追加を開くと作成済みPBendの `- create` が消えていた。11 Expression Controllerを選び、PBendの下で下降するSineを描いた。F11で90→33。I／Oの横拡縮で2レーンの曲線と時間格子を採取。Expression右端のマイナスで2レーンとも折りたたまれ、PB, Exprの要約になる。 |
| W98-11-050〜054、092 | DemoMIDIのPChannel 4のC5を選択しCtrl+C。別文書CaseCopy.sgp（タイトルSaved98）のPChannel 1、空の小節2で右クリックするとPaste → Merge／Overwriteを選べる。Merge後は宛先のC5が赤く選択された。 |
| W98-11-055〜064、093 | WindowでDemoMIDIへ戻りE5を選択してCtrl+X。CaseCopyの同じ小節位置でOverwriteを選ぶとC5が消え、E5が入った。宛先のUndoでC5が戻った時点でも、DemoMIDIの元のE5は消えたまま。DemoMIDIで別途UndoしてE5を戻した。宛先へ戻りRedoするとE5が再表示された。宛先を保存してDemoMIDIのCCを再び展開した。 |
| W98-11-065〜069 | 両文書とProjectを保存し、Close Projectの後で原版とWindowsを通常終了した。停止中にファイルを採取。VM再起動後、CaseCopyでE5、DemoMIDIで両レーンとF11の値を確認した。PBendはLinear 204→3685、ExpressionはSine 90→33。 |

RIFFでDemoMIDIの元のノート646件が全件一致。PChannel 4にPBendとCC11が1件ずつ増えた。PBendは実効960 clocks、長さ2,720、Reset値0、長さ38,976。CC11は実効4,800 clocks、長さ2,432。CaseCopyにはPChannel 1のMIDI 64が1件あり、論理開始3,072 clocks、オフセット13、長さ1,539、Velocity 90。Resetの発音と音声出力は未確認。[保存SHA-256](../../local/evidence/win98-producer-screenshots/W98-11/2026-11-29/saved-files.sha256) · [曲線とClipboard後のRIFF値](../../local/evidence/win98-producer-screenshots/W98-11/2026-11-29/clipboard-values.json)

## macOSで比較する箇所

WGUI-11-03・11-05で描画モード、点描枠、端点の選択、無効化、Reset、拡大時のイベント座標と2レーンの開閉を照合する。WGUI-11-06では同じ2文書とPChannelの差を使い、Merge／Overwriteの宛先、新規ノートのPChannelと値、文書別Undo／Redoを照合する。[WGUI-11](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-11-ノートccclipboard) · [旧原版のCC](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md) · [旧原版のClipboard](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md) · [MacのCCレーン](reconstruction-gui-cc-2026-11-11.md)

## 証拠と次の操作

原図46点、詳細4点、入力と保存物各4点。作業先を `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-11/2026-11-29/`、保管先をCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-11/2026-11-29/` とし、サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-11/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-11/2026-11-29/archive.sha256)

次はW98-12。専用コピー `C:\W98\W9812\QuickStart\QuickStart.pro` のheartlandを開き、既存のChord・Style・Band・Commandのイベントと空セルを確認する。続けてAdd New Tracksで残りの種類を加え、各Propertiesを採取する。
