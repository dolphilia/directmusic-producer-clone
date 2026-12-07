# HALion Sonic 7のBandからの音色選択

2026-12-07。HALion Sonic 7.5.10.1206、macOS arm64、AppKit／Reskia Release、固定JUCE 9.0.5で確認した。[共有ラックとMultiの記録](halion-sonic-shared-rack-2026-12-07.md)

## GM Modeの検証

- Sonicの `Options → Edit / MIDI → Program Changes → GM Mode` を選ぶと、確認画面の後で工場GM Multiが読み込まれた。全体プリセットを別プロセスで復元してもOptionsにGM Modeが表示された。検証用にModel CのAll Barsを別名で保存し、MediaBayのGM Sound列で127、Ratingを5にした。単体プリセットのメタデータにも `MusicalGmSound=127` と `MediaRating=5` が保存された。[SteinbergのGM Sound設定](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/managing_sounds/sounds_assigning_a_gm_program_change_number_t.html) · [登録画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-sonic-gm-band-2026-12-07.RruzLDZ8/registered-127.png)
- VST3の `S16 Program Change` に126/127を渡し、音声処理とメッセージ処理を進めてからch 16を鳴らすとオルガンへ変わった。切替後のプリセットでも登録名を確認し、別起動のch 16でオルガンを再演奏した。ch 1のピアノは維持された。エディターを開かない独立ホストでも約5秒後に発音を確認した。約16 msで700ブロックを処理した高速オフライン条件では旧音色が鳴った。待機の必要時間には音色・処理条件が関わり、5秒を一般的なロード上限とはみなさない。
- JUCEの通常のMIDI Program ChangeをSonic VST3へ渡した条件と、Sonic Audio Unitで同様に送った条件では音色が変わらなかった。MIDIケーブルに相当するCoreMIDIの仮想入力では、Sonic単体版のch 16が工場の `[GM 127] Applause` に変わり、ch 1とch 10のキット名が維持された。単体プリセット用のVST3 `IProgramListData` はインデックス0／15に成功を返したが、今回のSonic用単体プリセットではどちらの発音にも変化がなかった。[VST3でのMIDIとプログラムの対応](https://github.com/steinbergmedia/vst3_dev_portal/blob/main/src/pages/Technical%2BDocumentation/About%2BMIDI/Index.md)
- HALion 7も同版のVST3を起動し、過去のProgram Tableの状態を復元してMIDI Program Changeと `S1 Program Change` を比較した。今回は過去の音色の発音自体を再現できなかった。ロード済みのProgram Tableを使って `S1 Program Change` で音色が切り替わった過去の試験と、Character・Release Noise・Reverb・Cutoffを個別に公開した試験は既存記録を参照。音色を入れ替えると公開IDを別のつまみが使うことがあるため、名前と対象を再確認する。[HALion 7のProgram Tableとオートメーション](halion-7-followup-2026-11-24.md) · [SteinbergのProgram Table](https://www.steinberg.help/r/halion/7.5/en/halion/topics/program_table/program_table_r.html)

## Bandから使う

1. 共有HALion Sonicの `Open Editor` でGM Modeを有効にし、MediaBayで必要な音色のGM Sound番号を設定する。同じ番号に複数音色がある場合はRatingで選択が変わる。
2. `プラグイン音源 → GM Sound Names…` に `127=My Organ | 1=My Piano` のように登録する。表記はMediaBayと同じ1〜128。名前の対応はProjectに保存され、音色本体とRatingはSonicのMediaBayが管理する。
3. BandのInstrumentメニューで `HALion Sonic` から名前を選ぶ。SegmentのトラックのInstrumentメニューからも同じ名前を選べる。Bandには対応するGM番号が保存される。対象PChannelのルートだけで `S<n> Program Change` を変更する。GMのドラムが入るMIDI ch 10は名前指定の対象外。

停止中の通常のPrimary Segment再生では開始位置のBandから音色を先読みし、変更があったときは約5秒の準備を置く。停止操作で取り消せる。演奏中のBandは指定した物理時刻に切り替えを要求し、ロードはSonicが非同期で行うため、新音色の最初のノートには先行時間を取る。GM切り替えを有効にした範囲WAVも、先頭を準備して以降の処理を実時間に合わせる。既存のGMなしの書き出しは従来のオフライン速度で動作する。

## ReleaseとCore Audio

共有ラックとAudioPlayerを使う独立試験で、BandのGM番号を指定したケースと対照を同じテンポ、同じノートで比較した。48 kHz、PChannel 1からMIDI ch 1、PChannel 2からMIDI ch 16に配線。Band送信後、先行するch 1は両条件で同じピーク0.153424、後続のch 16は0.153424から0.206386に変化した。両条件でSF2のフォールバック、コールバック期限超過、停止後ピークは0。音響収録・聴取は実施していない。

- 製品GUIでGM Sound 127を登録し、BandのPChannel 2のInstrumentメニューから名前を選んだ。保存後にProject内の名前・番号と、Segment内のProgram Change 126を独立照合した。通常の再生操作で準備中の停止ボタンと、その後の再生位置の前進を確認した。[Bandでの選択](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-sonic-gm-band-2026-12-07.RruzLDZ8/gui/band-selection.png)
- 別起動の製品Releaseで範囲WAVを作成した。登録したオルガンの最初の発音が24,013フレーム、ピアノの対照は24,055フレーム。両方とも48 kHzで96,000フレーム、ピークは8,545／5,027 LSB。工場のDrawbar Organを選ぶProjectでも同じ経路で書き出した。CTestの161件が通過した。[PCMとWAVの測定値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-sonic-gm-band-2026-12-07.RruzLDZ8/verified-gm-audio.json) · [工場音色で試せるProject](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-sonic-gm-band-2026-12-07.RruzLDZ8/demo/Test.pro)

Projectを開いたときの先読みと、演奏中に空きスロットを使う方式を次の試験で照合した。[待ち時間と先読みの検証記録](halion-sonic-preload-2026-12-07.md)
