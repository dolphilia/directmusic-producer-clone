# UIF-04-14 ピックアップ付きSegmentの部分Repeat 1

## 原版と比較条件

O。SEG-10・12の図11〜14を確認した。原版はRepeat 1、端点 `2:1:1:0`〜`4:1:1:0` で、第4小節の直前から第2小節へ1回折り返す。図12のElapsed／Offsetは5.912／5.911秒、図13は7.034／3.079秒、図14の終了表示は12.009／0秒。本文ではピックアップが−0.625秒、MIDI 60が0.500秒、MIDI 63が2.500秒と6.500秒、MIDI 65が11.250秒に鳴り、末尾2音は検出されなかった。原版の入力SGPとWASAPI録音はチェックアウトに含まれていない。[原版の部分リピート](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md#有限リピート) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-14/original.sha256)

L。UIF-04-13で全区間Repeat 1を保存した4小節・4/4・120 BPMの6音素材を複製した。Start 0、Immediate／After Prepare Time、PChannel 1、Band0のPiano 1。1280 ptと900 ptで同じ操作を行い、通常幅で保存したProjectを別プロセスでも開いた。Release候補のSHA-256はUIF-04-12と一致した。[全区間Repeat 1の記録](ui-fidelity-uif-04-13-2026-11-13.md) · [比較素材のSHA-256](../../local/evidence/ui-fidelity/UIF-04-14/input.sha256) · [Release候補のSHA-256](../../local/evidence/ui-fidelity/UIF-04-12/release.sha256)

## 設定・保存・画面

両幅でLoop StartのBarを1から2へ、Loop EndのBarを5から4へスピンで変更して保存した。Repeat 1、Infiniteオフ、Clock Time Loopingオフ。SGPの変更は `segh` の両端点だけで、3072〜9216 ticksを記録した。両幅と別起動のSGPはバイト一致し、別起動の画面でも端点を復元した。無変更再保存でPROの子文書参照日時だけが更新された。[通常幅の設定](../../local/evidence/ui-fidelity/UIF-04-14/main-settings.jpg) · [900 ptの設定](../../local/evidence/ui-fidelity/UIF-04-14/narrow-settings.jpg) · [別起動の設定](../../local/evidence/ui-fidelity/UIF-04-14/reopen-settings.jpg) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-14/results.sha256)

通常幅の画面は、第3小節末（Elapsed／Offset 5.871／5.871秒）から第2小節（7.055／3.055秒）へ移り、ループ後に第4小節（11.204／7.204秒）へ進んだ。3試行のcallbackで、折り返しは1回、折り返し後のElapsedとOffsetの差は4秒。12288 ticks、Elapsed 12.000秒で自然終了し、再生ボタンは緑に、位置線とOffsetは先頭に戻った。原版とMacで撮影時刻や収録ツールバーの有無、タブと子窓の外観が異なる。Macは停止後も `Loop 1` を表示する。[原版とMacの画面比較](../../local/evidence/ui-fidelity/UIF-04-14/screen-comparison.png) · [ループ後の第4小節](../../local/evidence/ui-fidelity/UIF-04-14/main-outro.jpg) · [900 ptの終了画面](../../local/evidence/ui-fidelity/UIF-04-14/narrow-ended.jpg) · [callbackの検査](../../local/evidence/ui-fidelity/UIF-04-14/verification.json)

## 発音と判定

Core Audio出力の48 kHz・16 bit・ステレオWAVを収録し、最初の本体音より0.500秒前を原点とした。5 ms刻みで立ち上がり、60 ms窓で基音を照合した。3試行とも、MIDI 67は−0.625秒に1回、MIDI 60は0.500秒に1回、MIDI 63は2.500秒と6.500秒、MIDI 65は11.250秒に1回。右の追加小節の音は、元の予定時刻8.250／8.750秒と、繰り返し分を加えた12.250／12.750秒の周辺でピーク0だった。Repeat 0のPCMに本体2〜6秒のPCMを挿入した期待値と、3試行の演奏区間が左右ともサンプル一致した。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-14/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-14/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-14/reopen.wav) · [検査コード](../../local/evidence/ui-fidelity/UIF-04-14/verify.py)

通常幅の演奏SMFはPPQ 768。Note Onは0、1728、4800、10944、18240 ticks、各Note Offは144 ticks後。終端は19392 ticksで、最初のピックアップ960 ticksと本体・部分リピートを含む。今回のWAVはMacの代替音源の出力。実音の録音・聴取と物理MIDIは未実施。[演奏SMF](../../local/evidence/ui-fidelity/UIF-04-14/main.mid)

この条件を現行実装で受け入れた。Release CTest 145件が成功した。次は図15〜18に沿い、全区間Infiniteでの複数回の折り返しとStop Immediateを照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-14/ctest-release.log)
