# UIF-04-15 ピックアップ付きSegmentの全区間Infiniteと手動停止

## 原版と比較条件

O。SEG-10・12の図15〜18を確認した。原版は端点を `1:1:1:0`〜`5:1:1:0` に戻し、InfiniteをオンにするとRepeat 1が灰色になった。図16は2周目、図17は3周目の第1小節でElapsed／Offset 17.298／1.296秒。3周目の第2小節の音まで再生してStop Immediateを押すと、図18で緑の再生ボタンに戻り、停止位置に位置線が残った。終了表示は20.088／3.990秒。本文では保存後にInfiniteを解除するとRepeat 0へ戻った。原版の入力SGPとWASAPI録音はチェックアウトに含まれていない。[原版のInfiniteと手動停止](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md#infinite-と手動停止) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-15/original.sha256)

L。UIF-04-14の部分Repeat 1を保存した6音素材を複製した。本体4小節、4/4、120 BPM、Start 0、Immediate／After Prepare Time、PChannel 1、Band0のPiano 1。1280 pt・900 pt・別プロセスで、UIF-04-12と同じRelease候補を使用した。[部分Repeat 1の記録](ui-fidelity-uif-04-14-2026-11-13.md) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-15/input.sha256) · [Release候補のSHA-256](../../local/evidence/ui-fidelity/UIF-04-12/release.sha256)

## 保存と復元

両幅でReset Loop to Entire Segmentを押してInfiniteをオンにした。原版と同様にRepeat 1が灰色になり、音楽時刻の端点は有効。両幅のSGPはバイト一致した。変更は `segh` のRepeatと端点で、`0xffffffff` と0〜12288 ticksを保存した。別プロセスではInfiniteオン、灰色のRepeat欄は空欄、両端点を復元した。その場でInfiniteを解除するとRepeat 0となり、端点欄とリセットが無効になった。解除後の保存差はRepeatの4バイトだけ。さらに別プロセスでRepeat 0を読み直し、Play From Startで8.000秒の自然終了と先頭表示を確認した。[通常幅のInfinite](../../local/evidence/ui-fidelity/UIF-04-15/main-settings.jpg) · [別起動のInfinite](../../local/evidence/ui-fidelity/UIF-04-15/reopen-settings.jpg) · [解除したRepeat 0](../../local/evidence/ui-fidelity/UIF-04-15/cleared.jpg) · [解除後の自然終了](../../local/evidence/ui-fidelity/UIF-04-15/cleared-ended.jpg) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-15/results.sha256)

## 3周目と手動停止

Play From Startで2回折り返した。通常幅の画面では2周目にElapsed／Offset 9.231／1.231秒、3周目に17.316／1.316秒。3試行とも3周目の第2小節の音が終わってからStop Immediatelyを押し、callbackは5954 ticks（第2小節第4拍）で停止した。画面ではElapsed／Offset 19.876／3.876秒で、緑の再生ボタンと停止位置の線を保持した。3周目のElapsedとOffsetの差は16秒。手動操作のため原版とは停止時刻が異なる。Macは停止後も `Loop 2` を表示し、収録中のツールバー、タブと子窓の外観にも差がある。[原版とMacの画面比較](../../local/evidence/ui-fidelity/UIF-04-15/screen-comparison.png) · [900 ptの停止画面](../../local/evidence/ui-fidelity/UIF-04-15/narrow-stopped.jpg) · [別起動の停止画面](../../local/evidence/ui-fidelity/UIF-04-15/reopen-stopped.jpg) · [callbackの検査](../../local/evidence/ui-fidelity/UIF-04-15/verification.json)

Core Audio出力を48 kHz・16 bit・ステレオWAVに収録した。最初の本体音より0.500秒前を原点に、5 ms刻みの立ち上がりと60 ms窓の基音を確認した。3試行ともMIDI 67は−0.625秒に1回、MIDI 60は0.500／8.500／16.500秒、MIDI 63は2.500／10.500／18.500秒、MIDI 65は7.250／15.250秒。2周目以降のピックアップ相当時刻と末尾2音の予定時刻の周辺はピーク0。ピックアップから2周目の本体終端まではUIF-04-13の全区間Repeat 1と左右PCMが一致し、停止後も0.5秒以上の無音を収録した。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-15/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-15/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-15/reopen.wav)

通常幅の演奏SMFはPPQ 768。9個のNote On／Offの音高と時刻がWAVと一致し、終端は31490 ticks（ピックアップの960 ticksを含む）。MacのGUI収録は代替音源を使用した。実音の録音・聴取と物理MIDIは未実施。[演奏SMF](../../local/evidence/ui-fidelity/UIF-04-15/main.mid) · [検査コード](../../local/evidence/ui-fidelity/UIF-04-15/verify.py)

この条件を現行実装で受け入れた。Release CTest 145件が成功した。次は図19〜21に沿い、Clocktime 8秒で同じ4音と自然終了を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-15/ctest-release.log)
