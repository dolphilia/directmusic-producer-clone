# GUI-04C メトロノームとMIDI/Performance Options

2026-11-12（日本時間）。原版の全表示（O）で確認できるTransport Optionsの並びに、メトロノームの右クリック設定とMIDI/Performance Optionsを接続した。第1拍と他の拍のNote／Velocity、PChannel、Count-In Barsと適用範囲、MIDI入力・エコー、Latency、音声初期化、音源状態の項目は同梱Help（D）を参照した。[原版の全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [UI13の設定図と記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#transport-options)

## Macでの挙動

- メトロノームの左クリックは演奏中のクリックを切り替える。Count-Inは設定した小節数だけ先行し、楽曲とPlay Cursorは終了時に始まる。Record Onlyは停止中から録音を始める場合に適用する。All PlaybackはPrimaryと、停止状態からのSegment／Motif／Pattern試聴にも適用する。演奏中に重ねるSecondaryや予約済みの切替は共有時計で動き、DLSとWaveの素材単体の試聴は即時に鳴る。
- Macではクリックを指定音高の減衰サイン波で合成し、Velocityを振幅に反映する。選択したPChannelのAudioPathとOutput StatusのMute／Soloが作用する。対応する経路がない場合はモニターミックスへ送る。演奏WAVに入り、Core MIDIとSMFには楽曲とMIDI入力のイベントが入る。録音中のカウントはMIDI入力をモニターでき、カウント終了から文書に記録する。
- MIDI入出力、対応Port、内蔵モニター／Thru、外部MIDIの出力時刻補正を設定できる。UIF-04-69で録音入力とEcho MIDI Input Deviceを分け、Toggle MIDIから機器への入出力を一時停止できるようにした。Audio InitializationはCore Audioの出力先、サンプルレート、バッファ、レンダラーごとの発音上限1〜64を扱う。演奏・録音・収録中は音声初期化の変更を無効にする。SynthとDownload Statusには内蔵音源とDLS／Waveのロード量を表示する。GM Setのダウンロードに相当する処理はMac版の対応範囲外。[Toggle MIDIと入力の照合](ui-fidelity-uif-04-69-2026-11-14.md)
- 機器とメトロノームの設定はMacのアプリ設定に保存する。Transportの既定AudioPathはProjectのパスとAudioPathのGUIDで記憶する。各ダイアログの取消しで適用済みの値を保持する。これらのMacの音源、設定範囲と保存方法はIとして扱う。[設定画面と保存](../../apps/desktop/src/appearance/TransportOptions.cpp) · [再生とカウントイン](../../modules/engine/src/renderer.cpp) · [MIDI機器と出力時刻](../../modules/engine/src/midi_devices.cpp)

## Mac Releaseの照合

`Count Study.pro`の6/8、120 BPM、3音が重なるSegmentとDLS素材を使った。MacBook Proのスピーカーを48 kHz／256 framesに設定し、仮想Core MIDIの別プロセスで入力と出力を用意した。Core Audioが報告した出力レイテンシーは1,090 samples（22.7 ms）。外部MIDIの時刻補正は+12 msを設定し、保存と復元を確認した。

| 操作 | 画面・保存・収録の結果 |
| --- | --- |
| 1小節のAll Playback | PChannel 12、Note 38／40、Velocity 112／56を設定。クリック開始は0、12,000、24,000、36,000、48,000、60,000 frames。カウント中はElapsedが0でPlay Cursorは表示されず、楽曲のDLS PCMは72,000 framesから始まった。独立計算したクリック波形とint16で1以内の差だった |
| Record Onlyで再生と録音 | 先頭再生はすぐに始まった。停止後、編集位置からRecordするとカウントインが入った。仮想MIDIで送ったNote 72と75のOn／Offは両方Thruされ、カウント後の75だけが別名保存した `Recorded.sgp` に入った。開始1,571、長さ524 ticks、Velocity 85、Release 27をRIFFから読み戻した |
| 機器・AudioPath・発音上限 | 入力未選択時はモニターを無効にし、選択後はThruとRecord MIDIを操作できた。既定AudioPathの `Count Route` を選び、上限2で楽曲の3音に対してピーク2を確認した。出力モニターにはクリックのPChannel 12が出た |
| Cancelと別起動 | 発音上限を1へ、カウントを2小節へ変更してそれぞれ取り消し、上限2と1小節が残った。別プロセスで同じProjectを開き、入出力機器、Thru、+12 ms、AudioPath、48 kHz／256 frames、発音上限とクリック設定を確認した。再生中は音声初期化が無効で、停止後に発音数が0へ戻った |

Projectと3素材のSHA-256は前後で一致した。Release／DebugのCTest各141件、JUCEなしのASan／UBSan 140件が成功した。`transport_metronome` は6拍の位置、音高・Velocity、PChannel、発音上限、単独Secondaryのカウントインを確認し、`midi_take` はカウント中に押されたキーの解放だけで音符が作られないことを確認した。音響録音・聴取と物理MIDIの実機検証は対応する工程に残る。[入力・設定・収録](../../local/evidence/gui04c-options/) · [WAV／RIFFの独立照合結果](../../local/evidence/gui04c-options/verified.json) · [次の作業](../plans/original-gui-fidelity-plan.md#補助表示と試聴設定の受入)

## Core MIDIの回帰

初回と再試行ではThruに約170 msかかり、100 msの試験条件を超えた。当時のprobeはCore Audioの出力名とドライバ報告値を記録していなかったため、原因の特定には至っていない。出力先を指定できる `--audio-device <機器名>` と実際の出力名・レイテンシーの記録をprobeに追加した。内蔵スピーカー指定のRelease／DebugではThruが25.0／27.2 msで、入出力それぞれの切断・再接続、再接続後のNote On、Panic後の無音と残留鍵0を確認した。出力先省略での再試行も、内蔵スピーカーが選ばれ24.8 msで成功した。[初回](../../local/evidence/gui04c-options/regression/core-midi.json) · [再試行](../../local/evidence/gui04c-options/regression/core-midi-rerun.json) · [Releaseの内蔵出力](../../local/evidence/gui04c-options/regression/core-midi-speakers.json) · [Debugの内蔵出力](../../local/evidence/gui04c-options/regression/core-midi-debug-speakers.json) · [出力先省略](../../local/evidence/gui04c-options/regression/core-midi-default-device.json)
