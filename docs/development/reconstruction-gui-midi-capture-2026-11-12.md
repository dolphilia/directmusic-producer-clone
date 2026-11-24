# GUI-04 演奏中のMIDI収録

2026-11-12。R3-05のMIDI側を実装した。原版の全ツールバー表示には右側のMIDI出力欄が写っている。同梱Helpをもとに、出力先を選んで待機し、演奏開始で収録、停止で確定する。開始ボタンの右クリックに `Start at bar 1` と `Save lead-in measure` を用意した。[UI13の原版調査とHelp図](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export.md#wavemidi-export-toolbar)

## 操作と収録範囲

- View → Wave/MIDI Export Toolbarの右側で `.mid`／`.midi` の出力先を選び、演奏を止めた状態で `Arm MIDI Capture` を押す。待機は `Cancel MIDI Wait` で取り消せる。演奏が止まると自動で確定し、`Stop MIDI Capture` で演奏を継続したまま収録を確定することもできる。`Discard MIDI Take` は確定前の収録を破棄する。
- PrimaryとSecondaryのレンダラーが発行するSequence、個別試聴のPattern／Motif、BandとコントローラーのMIDIを、Core Audioのサンプル位置で受け取る。外部MIDIポートを接続せずに利用できる。Primaryの演奏時計を優先し、単独のSecondary／Motifはその試聴の時計を使う。本編開始で収録を確定対象にし、All PlaybackのカウントインはSMFの先行時間に反映する。Wave項目は音声として鳴り、Wave専用PChannelは収録SMFに現れない。[再生側の取得](../../modules/engine/src/renderer.cpp) · [カウントインの照合](ui-fidelity-uif-04-68-2026-11-14.md)
- 演奏のTempo／Time SignatureとMIDIを、768 PPQのSMF Format 1へ変換する。先頭空小節は開始時の拍子で1小節。PChannelを16単位のMIDI Portとチャンネルへ変換し、演奏元とPortごとにトラックを作る。ループ・切替・停止で保持音を閉じ、サステインを解除する。ファイル書き込みは別スレッドで行い、完了時に一時ファイルで保存先を置き換える。[SMF収録処理](../../apps/desktop/src/playback/MidiPerformanceCapture.cpp)

## Releaseでの照合

Releaseビルドの検証用コピーを再署名し、48 kHzのMacBook Pro内蔵出力で実行した。合成Projectは、6/8で始まる `Six Eight` と、`Capture Style` のMotif `Pulse` を持つ。Segmentは768 ticksで120から60 BPM、2,304 ticksで6/8から3/4に変わる。SequenceはPChannel 33、WaveはPChannel 49。MotifはPChannel 18で1回反復する。

| 操作 | 結果 |
| --- | --- |
| 出力先を選び、無演奏の待機を取り消す | 取消し後は開始ボタンに戻り、出力ファイルは作られなかった |
| 同じSegmentを2種類の開始位置で収録 | 両方とも7.500秒で自然終了。先頭のNote Onは `Start at bar 1` で0 ticks、`Save lead-in measure` で2,304 ticks。後続のTempo・拍子・CCと、終了時のNote Off／サステイン解除も2,304 ticksずれた。Waveが48,000フレーム発音した演奏で、Wave専用のPort 3にはイベントがなかった |
| Primary停止中にMotifを試聴 | 試聴開始で収録し、1回反復して自動確定した。Port 1の第2チャンネルで、0／3,072 ticksにNote On、768／3,840 ticksにNote Offを保存した |
| 出力先をディレクトリと競合させて確定 | エラーを表示し、競合先のマーカーと先に書いたSMFを保持。一時ファイルは残らなかった |
| 同じ出力先で再試行し、Transportを即時停止 | 5.877秒・4,898 ticksで確定。保持していた音符のNote OffとCC64の解除を同じtickに記録した |

独立したPythonのSMF読取で4ファイルを照合した。Projectと子文書4ファイルのSHA-256は一致。素材、Core Audioの時系列、SMF、独立検査の `check.py` と `audit.json` は `local/evidence/gui04-midi-capture/` にある。

Debug／ReleaseのCTest各131件、core ASan／UBSan 130件、`midi_performance_capture` のcore TSanが成功した。新しい試験ではカウントイン、PrimaryとSecondaryの同時発音、指定したrelease velocity、手動での収録確定、取消し、置換失敗と再試行を検査する。既存の範囲WAVと文書SMFの試験も成功した。[MIDI収録の回帰試験](../../tests/midi_file_tests.cpp)

後続の実装で、Style Trackの生成PatternとSegmentRefの内部SecondaryのMIDI取得・発音元別の停止を確認した。入力のMIDI Thruは収録範囲外。物理MIDI機器と音響録音・聴取は今回の照合に含めていない。[内部演奏のMIDI収録](reconstruction-gui-nested-midi-2026-11-12.md) · [GUI-04の受入条件](../plans/original-gui-fidelity-plan.md#gui-04の区切り)
