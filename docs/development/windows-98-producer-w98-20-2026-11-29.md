# W98-20 オプション・状態表示・WAV／MIDI書き出し

2026-11-29 JST。UTMのWindows 98 SE - Producer Trial、DirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。本体と子窓を最大化。独立した `C:\W98\W9820\QuickStart\` の初期5ファイルはCDの入力に一致。W98-19で原版が保存したDemoMIDI.sgpの作業コピーを加え、保存元と全バイト一致を確認した。再生は4/4、87 BPM。MIDIはStandard Stereo & Reverb、WAVはこのProjectのAudiopath1を使用した。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-20/2026-11-29/quickstart-guest-before.sha256) · [素材と出力の照合](../../local/evidence/win98-producer-screenshots/W98-20/2026-11-29/export-verification.json)

| 図ID | 操作と観測 |
| --- | --- |
| W98-20-010〜014 | ViewでTransport Optionsを表示。メトロノームを右クリックするとBeat One 117、Kick Drum 1、Other Beats 100、Side Stick、PChannel 10、Count-In 0でRecord Only。2小節とAll Playbackの変更をCancelし、開き直すと0とRecord Onlyが戻った。左クリックで有効と無効を切り替えた。 |
| W98-20-020〜024、090 | MIDI/Performance Options。MIDI InputはNoneのみ。Echo MIDI Inのチェックと17–32のOutput PChannels、Advancedの8行を撮影。音源候補はDirectMusic既定、Creative Music Synth [220]、Microsoft Synthesizer、MIDI Mapper。Cancelでこの試行の変更を確定せずに閉じた。 |
| W98-20-030〜034 | ViewのBookmarks。New Bookmarkでは空名のOKが無効。W98 Exportと入力すると確定でき、コンボ名と有効になった削除ボタンを確認した。 |
| W98-20-040〜052、091、092 | 停止時のSynth Status、空のOutput Status、Wave／MIDI欄の無効を採った。MIDI PickerのCancel後は空。CAP20.MIDを指定し、開始時点の選択にStart at bar 1とSave lead-in measure。Start at bar 1を保持して待機し、先頭再生で記録した。PChannel 4、5、10のメーターが出現し、7.644秒でVoices 5。主停止でMIDI欄は自動で空になり、Treeにファイルが現れた。同名で選択すると上書き確認が出た。NoとCancelで既存ファイルを保持した。 |
| W98-20-053〜056 | Output StatusのPChannel 4をクリックしてMuteを切り替えた。ダブルクリックでSolo、ほかの2件が灰色になった。右クリックのEdit PChannel NameはCancel。Synth StatusのReset後はピークと時刻が初期化された。 |
| W98-20-060〜072、093 | 新規Audiopath1にPChannel 1–16、Stereo、User Defined Bufferを作り、PaletteからFileOutputをドロップしてFileOutput1を追加した。TransportでこのAudioPathを選択。存在しない保存フォルダーではPath does not exist。CAP20.WAVの有効なパスで再試行し、Wave収録開始後にDemoMIDIを先頭再生。主停止後もWave欄は赤表示のまま。Waveの収録停止で欄が空になり、Treeに保存したファイルが現れた。 |

MIDIはFormat 1、7トラック、四分音符あたり768 tick。Velocityが正のNote OnはPChannel 4・5・10に71件。WAVは22,050 Hz・16ビット・ステレオ、570,335フレーム、25.866秒。非ゼロは199,529フレームで、収録開始から再生までの無音を含む。保存PCMのピーク絶対値は12,418。実機のスピーカーからの音は聴取していない。試行の最後にTransportのAudioPathをStandard Stereo & Reverbへ、Viewを4項目へ戻した。[出力と保存物のSHA-256](../../local/evidence/win98-producer-screenshots/W98-20/2026-11-29/saved-files.sha256) · [MIDIとPCMの照合](../../local/evidence/win98-producer-screenshots/W98-20/2026-11-29/export-verification.json)

## macOSで比較する箇所

Transport OptionsはCount-Inのラジオボタン、エコー範囲とMIDI候補の取消し。Bookmarksは空名の確定不可と登録直後のコンボ。Synth／Output Statusは複数PChannelが現れる順序、メーターとピークの更新、MuteとSolo、Resetを照合する。書き出しは未指定、待機、記録中、主停止、収録停止、正しい保存先への復帰を比較する。MIDIとWaveで主停止後の欄の挙動が異なることも確認する。[MacのTransport Options](reconstruction-gui-transport-options-2026-11-12.md) · [MacのSynth Status](reconstruction-gui-synth-status-2026-11-12.md) · [Macの書き出し](reconstruction-gui-wave-capture-2026-11-12.md)

## 証拠と次の操作

原図45点、詳細4点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-20/2026-11-29/`。保管先はCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-20/2026-11-29/`。サイズとSHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-20/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-20/2026-11-29/archive.sha256)

次はW98-21。ProducerのHelp → Contentsと、heartlandの編集画面からのF1を開く。別途保存したMicrosoft配布のFarm Demoを、UTMの作業コピーへ入れて起動する。
