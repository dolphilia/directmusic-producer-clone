# UIF-04-68 カウントインの演奏MIDI収録時刻

O。原版のUI13実機記録は、4/4、20小節、Wave Track 2行の作業用Segmentを **Start at bar 1** で収録した2本を解析している。両方ともFormat 1、1トラック、768 PPQで、Note On／Offは0件。Record Onlyは拍子とEnd of Trackがtick 0、All Playbackは拍子がtick 0と6144、End of Trackが6144だった。原版SMF本体は作業ツリーと指定2コミットにないため、本文の解析値を照合した。設定画像はUIF-04-66で目視済み。[原版のSMF観測](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#midi-と出力表示の照合) · [設定画像の照合](ui-fidelity-uif-04-66-2026-11-14.md)

L。macOS 15.6.1のReleaseで、メトロノーム有効、4/4・100 BPM・Count-In Bars 2、**Start at bar 1** を確認した。1280×828 ptでWaveのみの20小節を再生し、Waveが鳴った後に即時停止した。900×828 ptで音高60・Velocity 92、開始384・長さ384 tickの固定Sequenceを再生し、4小節の自然終了で確定した。48 kHzのCore Audio callbackでAll Playbackの4.800秒の待機、本編でのWaveと固定ノートの発音を確認した。[設定画面](../../local/evidence/ui-fidelity/UIF-04-68/wave-record-start-at-bar-1.jpg) · [Waveの収録完了](../../local/evidence/ui-fidelity/UIF-04-68/wave-all-finished.jpg) · [900 ptの待機](../../local/evidence/ui-fidelity/UIF-04-68/note-all-counting.jpg) · [素材の生成元](../../local/evidence/ui-fidelity/UIF-04-68/fixture.cpp)

| Releaseで収録したSMF | 4/4の拍子メタ（tick） | Note On／Off（tick） | End of Track（tick） |
| --- | --- | --- | --- |
| Waveのみ、Record Only | 0 | 0件 | 0 |
| Waveのみ、All Playback | 0、6144 | 0件 | 6144 |
| 固定ノート、Record Only | 0 | 384／768 | 12288 |
| 固定ノート、All Playback | 0、6144 | 6528／6912 | 18432 |

修正前のWave収録はどちらも拍子をtick 0に1回だけ記録し、終端は演奏の停止位置だった。先行クリックの拍間隔をCore Audioのサンプル位置からSMFのtickへ換算し、本編開始でも拍子メタを記録するようにした。本編に入るまでは収録を待機状態に保ち、先行中に停止した試行の時刻は次のテイクへ持ち越さない。MIDIトラックがない場合は最後のメタイベントで終わる。固定ノートの比較はMac側で行い、本編のNote On／Offに同じ6144 tickが加算されることを確認した。先行クリック由来のノートイベントは全4本で0件だった。[時計の通知](../../modules/engine/src/renderer.cpp) · [SMF生成](../../apps/desktop/src/playback/MidiPerformanceCapture.cpp) · [回帰試験](../../tests/midi_file_tests.cpp)

Waveのみの4/4メタと終端を原版本文に照合し、修正して受入。独立したPython読取でFormat 1、768 PPQと表の全値を検査し、Projectと素材のSHA-256が一致した。Release CTest 145件、core ASan／UBSan 144件成功。原版の発音ノート付きSMF、実音の録音・聴取と物理MIDIは未検証。[独立検査](../../local/evidence/ui-fidelity/UIF-04-68/verification.json) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-68/ax.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-68/ctest-release.log) · [ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-68/ctest-core-asan.log)
