# W98-15 Chord・ChordMap・Signpost

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px、16ビット、96 DPI。本体と子窓を最大化。Project Tree、Standard Toolbar、Transport Controls、Status Barを表示。独立した `C:\W98\W9815\QuickStart\` の初期5ファイルをCDの入力と原版起動前に照合した。heartlandの開始条件は4/4、137 BPM、約96 px／小節、Style Heartland。Chordmap1.cdpはこのProject内で新規作成した。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-15/2026-11-29/quickstart-guest-before.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-15-010〜018、090 | 新規Chordmap1を開くと左にパレットと空のChord Path、右にSignpostのC1・C2・SPとグループ列。SPの新規セルから2CMを作成し、4段のChord/ScaleとChord Inversionを採取した。2CMをFに割り当て、C1のRootを半音上げるとSharpsで2C#M、Flatsで2DbM。SPの右クリックでInsert into Chordmapを選ぶと第1小節に緑の三角付き2CMが出た。 |
| W98-15-019〜028、091 | 左右の分割線を右にドラッグしてChord Pathを拡張。パレットのD Mを保持してTree側へ移動すると禁止、Pathの第2小節へ入ると追加カーソル。解放後に2DMが赤く選択された。開始2CMの右の小さいボックスから2DM本体へドラッグし、保持中の黒い仮線と解放後の赤い線を採取した。Connection PropertiesのWeightは50、固定長のMin／Maxは無効。 |
| W98-15-029〜033 | 第3小節の空欄を右クリックしてInsert。2CMを置き、Toggle End Signpostで赤い終点フラグを付けた。2DMの接続ボックスから終点2CMへ接続を追加した。 |
| W98-15-040〜050 | heartlandへChordmapとSignpost Trackを同時に追加。参照を設定せずCompose Chordsを押すとChordMapとStyleまたはPatternを求める警告が出た。Chordmap1 Majorを小節1に指定し、3小節目にSignpostを挿入。Group F・Cadenceオンで `^F`。 |
| W98-15-051〜056、092 | 単一SignpostでCompose Chordsを押すと既存のChord列が消え、小節3に2CMが出た。Undoで元の2DM、1Bm7、1GM9を含む列、Redoで生成した2CMが戻った。小節1にCadenceオフのFを足してもう一度生成すると、小節1〜3の先頭に2CM、2C#M、2CM。ChordMapのC1はFlats表示だったが、Timelineは2C#Mと表示した。 |
| W98-15-057〜058 | 同じProducerプロセスでProjectを閉じて開き直し、生成した3コード、2つのSignpost、Chord Pathの表示範囲内の3ノードと2本の接続、C1のFlats表記を確認した。 |

このケースではChordMapの和音試聴および生成後の実音を確認していない。Chord/ScaleとInversionのパレットについてはW98-01とW98-12のTimeline Chord Propertiesも参照する。保存ファイルで3コードの位置は0・3,072・6,144 clocks、4つのSubChord rootはそれぞれ12・13・12。Signpostは0でF、6,144でCadence付きF。ChordMapには4ノードを保存し、有効な2本の接続は重み50、固定4拍だった。[保存SHA-256](../../local/evidence/win98-producer-screenshots/W98-15/2026-11-29/saved-files.sha256) · [RIFF照合](../../local/evidence/win98-producer-screenshots/W98-15/2026-11-29/chord-riff-verification.json)

## macOSで比較する箇所

WGUI-15ではChord/ScaleとInversionの4段、Rootの半音スピンと表示名の切り替え、Signpost列のグループ割り当て、設定値とPathの表示を照合する。Pathはパレットの追加と禁止境界、接続中の仮線、確定線と選択の解除、固定長で無効な入力欄を確認する。ComposeではChordMapが空の警告でChordsを維持し、設定済みで1件と2件のSignpostを比較し、CadenceのC1とUndo／Redoが同じ小節に入ることを確認する。[WGUI-15](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-15-和声variation選択style-seed) · [MacのChordMapとCompose](reconstruction-gui-compose-chords-2026-11-12.md)

## 証拠と次の操作

原図43点、詳細3点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-15/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-15/2026-11-29/`。サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-15/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-15/2026-11-29/archive.sha256)

次はW98-16。独立した `C:\W98\W9816\QuickStart\QuickStart.pro` を開き、File → NewでAudioPathを作って、Mix Group、Bus、Buffer、Effects List、Effect Paletteの初期状態を採る。
