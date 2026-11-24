# UIF-04-13 ピックアップ付きSegmentの全区間Repeat 1

## 原版と比較素材

O。SEG-10・12の図7〜10を確認した。原版はRepeat 1を設定し、Reset Loop to Entire Segmentで端点を `1:1:1:0`〜`5:1:1:0` にした。Play From Startで第4小節から第1小節へ1回戻る。図8のElapsed／Offsetは7.430／7.429秒、図9は9.166／1.164秒、図10は16.002／0秒。ピックアップは初回だけ、本体3音は2周とも発音し、右の追加小節は無音。原版のSGPとWASAPI録音はチェックアウトに含まれていない。[原版の全区間リピート](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md#有限リピート) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-13/original.sha256)

L。UIF-04-11の合成Projectを複製した。本体4小節、4/4、120 BPM、Start 0、Immediate／After Prepare Time、PChannel 1、Band0のPiano 1。ピックアップ1音、本体3音、右の追加小節2音と両側の格子を維持した。1280 pt・900 pt・保存後の別プロセスで、UIF-04-12と同じRelease候補を使った。[元の素材と設定](ui-fidelity-uif-04-11-2026-11-13.md) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-13/input.sha256) · [Release候補のSHA-256](../../local/evidence/ui-fidelity/UIF-04-12/release.sha256)

## 設定・保存・画面

両幅でLoopの上向きスピンを1回押し、Repeat 0から1へ変更した。端点が有効になり、Loop Endはすでに第5小節先頭を表示した。Reset Loop to Entire Segmentを押してから保存すると、明示的な端点0〜12288 ticksを記録した。元のSGPとの差は `segh` のRepeatとLoop Endだけ。両幅と別起動のSGPはバイト一致し、別起動でRepeatと両端点を復元した。無変更の再保存でPROの子文書参照日時だけが更新された。[通常幅のLoop](../../local/evidence/ui-fidelity/UIF-04-13/settings.jpg) · [900 ptのLoop](../../local/evidence/ui-fidelity/UIF-04-13/narrow-settings.jpg) · [別起動のLoop](../../local/evidence/ui-fidelity/UIF-04-13/reopen-settings.jpg) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-13/results.sha256)

通常幅の画面では第4小節（Elapsed／Offset 7.631／7.631秒）から第1小節（9.082／1.082秒）へ位置線が移り、自然終了後に緑の再生ボタンと先頭の位置線に戻った。3試行のcallbackで折り返しを1回確認し、2周目のElapsedとOffsetの差は8秒だった。すべて12288 ticks、Elapsed 16.000秒で自然終了し、画面のOffsetと編集カーソルは0。Macは停止後も `Loop 1` を表示する。原版とMacで撮影時刻、タブと子窓の外観、収録ツールバーの表示が異なる。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-04-13/screen-comparison.png) · [900 ptの折り返し後](../../local/evidence/ui-fidelity/UIF-04-13/narrow-after-wrap.jpg) · [通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-13/main-series.jsonl) · [別起動のcallback](../../local/evidence/ui-fidelity/UIF-04-13/reopen-series.jsonl)

## 発音の照合

Wave CaptureでCore Audio出力を48 kHz・16 bit・ステレオで収録した。最初の本体音MIDI 60の立ち上がりより0.500秒前を原点とし、5 ms刻みのピークと60 ms窓の基音を照合した。3試行とも、ピックアップのMIDI 67が−0.625秒に1回、MIDI 60／63／65が0.500／2.500／7.250秒と8.500／10.500／15.250秒に鳴った。2周目のピックアップ相当時刻7.375秒と、各周の末尾2音の予定時刻の周辺はピーク0。初回のPCMはUIF-04-12のRepeat 0と一致し、両周の本体PCMも左右ともサンプル一致した。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-13/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-13/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-13/reopen.wav) · [独立検査結果](../../local/evidence/ui-fidelity/UIF-04-13/verification.json)

通常幅の演奏SMFはPPQ 768。Note Onは演奏収録の原点から0、1728、4800、12096、14016、17088、24384 ticks、各Note Offは144 ticks後。終端は25536 ticksで、初回のピックアップ960 ticksと本体2周を含む。収録はMacの代替音源を使った。実音の録音・聴取と物理MIDIは未実施。[演奏SMF](../../local/evidence/ui-fidelity/UIF-04-13/main.mid) · [検査コード](../../local/evidence/ui-fidelity/UIF-04-13/verify.py)

この条件を現行実装で受け入れた。Release CTest 145件が成功した。次は図11〜14の部分Repeat 1で、第2小節から第4小節先頭までの範囲、折り返し、末尾までの発音を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-13/ctest-release.log)
