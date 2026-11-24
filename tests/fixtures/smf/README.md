# Standard MIDI File fixtures

2026-11-11に本プロジェクトで作成した最小入力。外部の楽曲・録音・GM音源を含まない。生成内容は`tests/midi_file_tests.cpp`の`golden()`と`source()`に対応する。バイナリは独立したPythonの`struct.pack('>IHHH', ...)`とVLQ関数で組み立てた。プロジェクトのSMF encoderによる自己生成だけを入力根拠にしない。

| ファイル | 内容 | bytes／SHA-256 |
| --- | --- | --- |
| RunningStatus.mid | format 0、480 PPQ、bank CCのrunning status、program 41、C4、release velocity 23、Tempo、EOT | 52／`3fc316dbaf564ab538bea5ddfeb565406426dcdde3b8c2b3798694c6960b08f6` |
| PortsAndControls.mid | format 1・2 tracks、480 PPQ、120 BPM、3/8・36 MIDI clocks/click、port 2・MIDI channel 5、bank 1:2・program 41、sustain・bend・poly/channel pressure、1音、歌詞「歌」、F0とF7 | 138／`1d7d4b57de5ceffc476870c0059ce11660ef8f7390fb703779f4fae747ee97ad` |

PortsAndControlsは、音符on=0、key off=480、sustain off=960 MIDI ticks、release velocity=23。Producerではon=0、duration=768、sustain off=1536、PChannel=37（内部値36）となる。1本目のtrackはTempo／Time Sig／名前のみで、2本目が演奏track。異なるPChannelを単純なmodulo 16で重ねないための入力でもある。

標準MIDIファイルの構造は[MIDI AssociationのSMF資料入口](https://midi.org/standard-midi-files)、相互読込の独立した実装は固定版JUCEの`juce_MidiFile.cpp`を参照する。JUCEとの検査はMac構成だけで行い、JUCEなしcore検査とは区別する。SMFの全仕様対応や原版の音色比較をこの入力だけで証明しない。
