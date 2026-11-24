# UIF-04-16 ピックアップ付きSegmentのClocktime 8秒

## 原版と比較条件

O。SEG-10・12の図19〜21を確認した。Repeat 0の4小節をClocktimeに切り替えると、0分8秒0ミリ秒と参考値の4 Measuresを表示し、確定後のLengthは `0:08:000`。Start atは `1:1:1:0`。先頭再生では小節指定と同じ4音が鳴り、右の追加小節の2音は検出されなかった。自然終了時の表示はElapsed 8.005秒・Offset 0。原版の入力SGPとWASAPI録音はチェックアウトに含まれていない。[原版のClocktime 8秒](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md#clocktime-と末尾2音を本体に入れた比較) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-16/original.sha256)

L。原版の保存値と揃えるため、UIF-04-11のRepeat 0・ループ端点0〜0の素材を複製した。本体4小節、4/4、120 BPM、Start 0、Immediate／After Prepare Time、PChannel 1、Band0のPiano 1。1280 pt・900 pt・別起動で、UIF-04-12と同じRelease候補を使用した。[4小節の比較素材](ui-fidelity-uif-04-11-2026-11-13.md) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-16/input.sha256) · [Release候補のSHA-256](../../local/evidence/ui-fidelity/UIF-04-12/release.sha256)

## 表示と保存

両幅でSegment LengthのClocktimeを選び、換算された0分8秒0ミリ秒を確定した。参考値は4 Measures、Extension bars 1とDisplay pick-up barオンを保持した。確定後と別起動のLengthは `0:08:000`。別起動でLengthを開き直し、Clocktimeの選択と各欄を確認してCancelした。画面には左のピックアップ1音、本体3音、右の追加小節2音が残った。原版とMacでウィンドウ枠、Segment Propertiesのタブ、子窓とツールバーの配置に差がある。[原版とMacの画面比較](../../local/evidence/ui-fidelity/UIF-04-16/screen-comparison.png) · [900 ptのLength](../../local/evidence/ui-fidelity/UIF-04-16/narrow-draft.jpg) · [別起動のLength](../../local/evidence/ui-fidelity/UIF-04-16/reopen-draft.jpg)

保存したSGPの変更は `segh` の参照時刻長80000000（100 ns単位）と長さフラグ1。音楽時刻長12288 ticks、Repeat・Start・両ループ端点0、Boundary `0x400` と全トラックを保持した。3試行のSGPは無変更再保存後もバイト一致した。PROの差は子文書の参照日時だけだった。[保存値の検査](../../local/evidence/ui-fidelity/UIF-04-16/verification.json) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-16/results.sha256)

## 発音と自然終了

Play From StartでCore Audio出力を48 kHz・16 bit・ステレオWAVに収録した。最初の本体音より0.500秒前を原点に、5 ms刻みの立ち上がりと60 ms窓の基音を照合した。3試行ともMIDI 67／60／63／65が−0.625／0.500／2.500／7.250秒に鳴り、MIDI 69と71の予定時刻8.250／8.750秒の周辺はピーク0。ピックアップから本体終端までの左右PCMは、UIF-04-12の小節指定・Repeat 0とサンプル一致した。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-16/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-16/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-16/reopen.wav) · [検査コード](../../local/evidence/ui-fidelity/UIF-04-16/verify.py)

全試行でcallbackは12288 ticks、Elapsed 8.000秒で自然終了した。画面では緑の再生ボタン、先頭の位置線とOffset 0に戻った。通常幅の演奏SMFはPPQ 768で、Note Onは0、1728、4800、12096 ticks、各Note Offは144 ticks後。終端13248 ticksはピックアップの960 ticksと本体を含む。GUIの収録はMacの代替音源を使用した。実音の録音・聴取と物理MIDIは未実施。[900 ptの終了画面](../../local/evidence/ui-fidelity/UIF-04-16/narrow-ended.jpg) · [別起動のcallback](../../local/evidence/ui-fidelity/UIF-04-16/reopen-series.jsonl) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-16/main.mid)

Clocktime 8秒を現行実装で受け入れた。Release CTest 145件が成功した。次は図22〜25に沿い、5小節へ延ばすと右の2音が本体に入って鳴ることを確認する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-16/ctest-release.log)
