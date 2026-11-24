# formats

SMF、WAV、RIFF、旧DirectMusic形式のcodec、旧形式からの変換、変換レポートを所有する。`music`と必要なcodecへ依存し、`project`、再生エンジン、GUIへは依存しない。

ターゲットは`producer_formats`。現在は未知chunk・paddingを保持するRIFF、UTF-16LE、GUID、JAZP参照、Segment／Sequence・CC・Tempo・拍子・track・Infoの編集とrecordを保持するclipboard、DLS／WaveのPCM読み取り・8／16-bit interleaved PCM編集、SMF codecとformat 0／1・PPQからSegmentへのimport／exportを実装している。歌詞・SysEx等の保持と演奏対応は区別し、[SMF記録](../../docs/development/reconstruction-r3-midi-2026-11-11.md)に範囲を記す。Project全体の保存手順は`project`側で扱う。

旧[RIFF処理](../../legacy/windows/src/producer/riff.cpp)、[MIDI import](../../legacy/windows/src/producer/midi_import.cpp)、[Style](../../legacy/windows/src/producer/style.cpp)等を参照する。未知データ保持と、そのデータを演奏できることを区別する。

Bandは`band.h`でstandalone／Segment所有を識別し、既知のinstrument field・logical／physical時刻を更新する。opaque header・collection descriptor・未知chunk・paddingは保持する。型付き投影は別の編集可能な正本にしない。

DLSは`dls_edit.h`でInstrument／Region／sample・loop・static EG1を更新する。Wave poolの伸縮・追加時は既存cueを維持してoffsetを再計算する。WVPとpool Waveの相互コピーではPCM・sample metadataを保持し、新しいIDを付ける。PCM編集では未知のheader・record拡張・tailを保持する。新規Unicode名は補助UNFOへ置き、既存INFOのcodepageを一括変換しない。

`wave_edit.h`のtrimは半開frame範囲を保持し、既知のcue／labelled range・WSMP／SMPL loop・factを同時に更新する。DLSでは明示Region overrideとpool offsetも同時更新する。Region追加・複製・削除も同じRIFF／Document command境界を使う。範囲と制限は[PCM編集記録](../../docs/development/reconstruction-r4-pcm-2026-11-11.md)を参照。

`wave_track.h`はnative Waveのclock／music-time配置、GUID参照、sample loopと既知propertyを編集する。Wave authoringはWVP、runtimeはWAV。`wave_edit.h`にはmono／stereoを平均しないdecodeも追加した。対応範囲は[Wave記録](../../docs/development/reconstruction-r4-wave-2026-11-11.md)を参照。

Waveのpublic APIは`wave_edit.h`／`wave_track.h`。WSMPとauthoring nameの共通更新はDLS codec側の実装も共有しており、WAV importの新GUID化とsample編集は`dls_edit.cpp`で定義する。
