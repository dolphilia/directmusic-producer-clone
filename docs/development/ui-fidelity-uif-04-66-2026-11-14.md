# UIF-04-66 Record OnlyとAll Playbackの2小節カウントイン

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-15-record-count-two.jpg`、`opt-23-midi-start-readback.jpg`、`opt-31-count-all-playback.jpg` | 両方式とも2小節。MIDI開始はStart at bar 1。 |
| `opt-27-record-only-first.jpg` | 通常試聴でカーソルは第1小節の途中。Elapsed 1.812秒、Offset 1.509秒。 |
| `opt-38-all-playback-first.jpg`、`opt-39-all-playback-counting.jpg`、`opt-40-all-playback-boundary.jpg` | 停止用の赤いボタンと先頭の位置線。3枚とも直前のElapsed 5.420秒とOffset 0を表示。 |
| `opt-41-all-playback-moving.jpg`、`opt-42-all-playback-later.jpg`、`opt-43-all-playback-stop.jpg` | 開始後はElapsed／Offsetが0.242／0.201秒から4.269／3.557秒へ進む。停止画面は4.650／3.783秒で緑の開始ボタンが戻る。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#2小節のカウントイン) · [原版10枚の比較](../../local/evidence/ui-fidelity/UIF-04-66/original-overview.jpg) · [原版の時刻欄](../../local/evidence/ui-fidelity/UIF-04-66/original-time.jpg)

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 pt。最終照合には4/4・20小節、100 BPM・速度100%、Wave Track 2行の合成Segment1を両方式で使用した。第3小節の先頭に0.5秒のWaveを置いた。100 BPMはMac側の比較条件。原版撮影時の実効テンポとElapsed／Offsetの比率を生じた設定は資料から確定できない。変更前の予備試行は120 BPMで行い、All Playback開始時に直前のElapsed 16.715秒が0へ戻ることを確認した。カウントイン中にStatus BarのElapsedを更新せず、本編開始後に本編の時計へ戻すよう修正した。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-66/fixture.cpp) · [変更前の待機](../../local/evidence/ui-fidelity/UIF-04-66/before-all-waiting.jpg) · [原版とMacの時刻欄](../../local/evidence/ui-fidelity/UIF-04-66/timing-comparison.png)

両幅でメトロノームを有効にし、Record Onlyの通常試聴は先頭から進み、最初のcallback診断で本編0.139秒と0.203秒だった。All Playbackでは赤い停止ボタンが出たまま、位置線とOffsetは先頭、Elapsedは直前の14.784秒と4.203秒を保持した。48 kHzのcallback診断で100 BPMの8拍、230,400 frames（4.800秒）の境界を挟む待機と本編を照合した。待機中の本編tickとWaveの処理フレーム数は進まず、出力に非無音フレームがあった。本編に入るとElapsedと位置線が進み、Waveの処理開始位置は本編4.800秒に一致した。本編で即時停止すると5.237秒と5.216秒で位置線と停止位置を保持し、緑のボタンへ戻った。[Record Onlyの進行](../../local/evidence/ui-fidelity/UIF-04-66/main-record-moving.jpg) · [900 ptの待機](../../local/evidence/ui-fidelity/UIF-04-66/narrow-all-boundary.jpg) · [900 ptの本編開始](../../local/evidence/ui-fidelity/UIF-04-66/narrow-all-moving.jpg) · [本編中の停止](../../local/evidence/ui-fidelity/UIF-04-66/main-all-stopped.jpg)

通常幅でMIDI収録設定のStart at bar 1を読み出し、両方式の試聴は収録を開始せずに実施した。原版のElapsedとOffsetには比率の差があり、Macの固定100 BPM・速度100%では両値は同じペースで進む。素材と画面の時刻は別々に記録した。Projectと素材は全バイト一致、Release CTest 145件成功。通常試聴のカウントインと表示を修正して受入。MIDI収録時刻、待機中の即時停止とメトロノーム無効時の動作は次の照合に残る。実音の録音・聴取と物理MIDIは未検証。[MIDI開始設定](../../local/evidence/ui-fidelity/UIF-04-66/main-midi-start.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-66/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-66/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-66/ctest-release.log)
