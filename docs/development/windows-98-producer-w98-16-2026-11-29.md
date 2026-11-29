# W98-16 AudioPath Designer

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。本体と子窓を最大化。Project Tree、Standard Toolbar、Transport Controls、Status Barを表示。独立した `C:\W98\W9816\QuickStart\` の初期5ファイルはCDの入力と同じ。Audiopath1.aupとAudiopath2.aupはこのProjectで作成した。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-16/2026-11-29/quickstart-guest-before.sha256)

| 図ID | 操作と観測 |
| --- | --- |
| W98-16-010〜018、090 | File → New → Audiopath。空のAudiopath1で最初のAdd/Remove PChannelsをEscで閉じると、文書は空のまま残った。別のAudiopath2をStandard Stereo & Reverbで作ると、Standard StereoとStandard Reverbの2行。Audiopath1に戻り、Mix Group列からInsert Mix Group。Addを2回押してPChannel 1と2を登録するとStereo (L+R)とUser Defined Bufferになった。 |
| W98-16-019〜022 | Busの右クリックからAdd/Remove Buses。使用中Left／RightからLeftを暫定で外した。Esc後にStereo (L+R)を保持した。 |
| W98-16-023〜031 | Effectsの空きからInsert Effectを選ぶと既定はChorus、名前Chorus1。PaletteのEchoを保持すると追加カーソルになり、解放後にEcho1がChorus1の後ろに入った。同じ行の先頭へのドラッグでは順序が変わらず、Chorus1を切り取ってEcho1を選び貼り付けるとEcho1、Chorus1となった。 |
| W98-16-032〜035、091 | Echo1を選びEdit Effect Properties。Feedbackを50から暫定30へ動かしてCancel。開き直すと50に戻った。 |
| W98-16-040〜048、092 | Insert Send直後の宛先はStandard Env. Reverb。Sendレベルの単位は1/100 dB。−600を入力してOK。Otherを選ぶと既定GUIDの入力画面が開き、未変更と不正文字列のいずれでもOKは無効。Esc後は元の宛先を保持した。 |
| W98-16-049〜058、093 | PChannelなしでMix Group1を追加すると、Bus None・User Defined。既存Sendの候補にMix Group1が増え、確定時は行末もSend (Mix Group1)となった。受信BufferはChannels 2、Pan Mid。Volumeを下スピンで−1にした。Paletteの分割線とMix Group列見出しは、保持中の仮線と解放後の配置を採取した。 |
| W98-16-059〜062 | 同じProducerプロセスでProjectを開き直してAudiopath1を表示。2行、Effects Listの順、列・ペイン位置、受信Bufferの−1、Mix Group1宛てのSendと−600が復元された。 |

演奏や録音はこのケースでは行っていない。PaletteからのEcho追加と、行内のドラッグによる並べ替えは別々の操作として採取した。

## macOSで比較する箇所

Mix Group、Bus、Buffer、Effects ListとPaletteの境界、フォーカスされたセルと隣接セルの選択色を比べる。PChannel追加とBusのCancel、Paletteからの追加とCut／Pasteで確定する順序、Echo設定の取消し、送信先候補に新しい受信行が現れる時点を照合する。Send欄とセル名の連動、無効なGUIDでは確定できないこと、受信Bufferの負値が再読込後も表示されることを確認する。[MacのAudioPath Designer](reconstruction-gui-audiopath-designer-2026-11-12.md) · [macOSの表と効果セル](macos-reskia-audiopath-2026-11-29.md) · [旧原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-08-audiopath-editing.md)

## 証拠と次の操作

原図49点、詳細4点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-16/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-16/2026-11-29/`。サイズとSHA-256を照合した。[保存SHA-256](../../local/evidence/win98-producer-screenshots/W98-16/2026-11-29/saved-files.sha256) · [図索引](../../local/evidence/win98-producer-screenshots/W98-16/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-16/2026-11-29/archive.sha256)

次はW98-17。独立した `C:\W98\W9817\QuickStart\QuickStart.pro` を開き、File → NewでContainerを作ってAdd/Remove Filesの3一覧を採る。
