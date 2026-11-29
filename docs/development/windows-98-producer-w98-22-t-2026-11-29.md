# W98-22-T Chord、Groove、Style、Band、Patternの移動

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。W98-12の `QuickStart` を `C:\W98\W9822T\QuickStart` に複製し、heartlandを最大化した。開始時は4/4、137 BPM、約96 px／小節。W98-22で採取したイベントに続けて、heartlandにすでにあったChord、Groove、Style、Bandと、W98-12で入力した内蔵PatternのC5を使った。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-22-T/2026-11-29/quickstart-input.sha256) · [W98-22のイベント](windows-98-producer-w98-22-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-22-T-010〜016 | 小節3のChord `1Bm7` と小節1のGroove `(87)` を、それぞれ1小節右へドラッグ。保持中は元イベントが反転し、解放後に宛先が反転した。Ctrl+Zで元の位置へ戻した。Chordは再描画後の位置を確認した。 |
| W98-22-T-017〜023 | Style `Heartland` を小節1から3へドラッグし、保持中にEscを押すと小節1に残った。同じドラッグをEscなしで解放すると小節3へ移った。Band `Default` も左端のラベルから小節1→3へ移動した。各移動後に元位置へUndoした。 |
| W98-22-T-024〜032、090、091 | 内蔵Patternを展開し、横ズームを拡大してC5ノートの長い水平面を出した。中央の四方向カーソルからドラッグすると、保持中は元位置の灰色の影と宛先の赤い矩形が出た。解放で赤いノートが宛先へ移る。別のドラッグでは保持中のEsc後にも移動が残り、Ctrl+Zで元時刻に戻った。Note PropertiesでC5、Velocity 127、Start 1:2:3:0を確認した。 |
| W98-22-T-033〜034 | Propertiesを閉じ、Patternを折りたたんでClose Project。heartland.sgpの保存確認でNo Allを押した。Windowsを通常終了し、FATを読み取り専用で照合するとheartland.sgpを含む8素材は元のW98-12のバイト列と一致した。QuickStart.proにだけバイト差があった。 |

## macOSで比較する箇所

Chord・Groove・外部Style・Bandのラベルどこから移動できるか、選択色と確定位置、UndoとEscで残るイベントを照合する。内蔵Patternでは横拡大で変わるノートの当たり判定とカーソル、元位置と移動先の描画、EscとUndoが位置に及ぼす差を比較する。[MacのGrooveとLyric](reconstruction-gui-groove-lyric-2026-11-12.md) · [Macの外部Style Track](reconstruction-gui-style-track-2026-11-12.md) · [Macの内蔵Pattern](reconstruction-gui-embedded-pattern-2026-11-12.md)

## 証拠

原図25点、詳細2点。CT2000X8に56ファイルを収録し、サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-22-T/2026-11-29/figure-index.jsonl) · [終了時SHA-256](../../local/evidence/win98-producer-screenshots/W98-22-T/2026-11-29/quickstart-final.sha256) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-22-T/2026-11-29/archive.sha256)
