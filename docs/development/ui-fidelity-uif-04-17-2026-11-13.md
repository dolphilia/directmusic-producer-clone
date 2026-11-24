# UIF-04-17 5小節に延ばして末尾2音を本体で再生

## 原版と比較条件

O。SEG-10・12の図22〜25を確認した。Clocktime 8秒からNumber Measuresの5小節へ切り替えると、参考表示は `0:10:000`。右の2音は同じ横位置で白い第5小節に入り、灰色の追加小節はその右へ移った。Play From Startで第5小節へ進み、MIDI 69と71が8.250秒と8.750秒に鳴った。図24はElapsed／Offset 8.579／8.578秒、図25の終了表示は10.006／0秒。原版の入力SGPとWASAPI録音はチェックアウトに含まれていない。[原版の5小節の対照](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md#clocktime-と末尾2音を本体に入れた比較) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-17/original.sha256)

L。UIF-04-16でClocktime 8秒を保存した6音素材を複製した。4/4、120 BPM、Repeat 0、Start 0、Immediate／After Prepare Time、PChannel 1、Band0のPiano 1。1280 pt・900 pt・別起動で同じRelease候補を使用した。[Clocktime 8秒の照合記録](ui-fidelity-uif-04-16-2026-11-13.md) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-17/input.sha256) · [Release候補のSHA-256](../../local/evidence/ui-fidelity/UIF-04-12/release.sha256)

## 表示と保存

両幅でNumber Measuresに戻し、上向きスピンで4から5に変更した。参考表示は `0:10:000`。確定前の無効なClocktime欄には0分8秒0ミリ秒と4 Measuresが残り、Extension bars 1とDisplay pick-up barオンを保持した。確定後と別起動のLengthは `5 Bars`。第5小節の背景は灰色から本体の色に変わり、2音の横位置は同じだった。灰色の追加小節は第6小節相当の位置に移った。原版とMacでタブ、子窓、収録ツールバーの外観に差がある。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-04-17/screen-comparison.png) · [Macの4小節と5小節](../../local/evidence/ui-fidelity/UIF-04-17/four-to-five.png) · [別起動のLength](../../local/evidence/ui-fidelity/UIF-04-17/reopen-draft.jpg)

SGPの変更は `segh` の音楽時刻長12288→15360 ticks、参照時刻長80000000→0、長さフラグ1→0。Start・Repeat・両ループ端点0とBoundary `0x400`、全トラックのバイト列を保持した。MIDI 69と71の保存位置は12672／13440 ticks。両幅と別起動のSGPは無変更再保存後もバイト一致した。PROの差は子文書の参照日時だけだった。[保存値の検査](../../local/evidence/ui-fidelity/UIF-04-17/verification.json) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-17/results.sha256)

## 発音と自然終了

Play From StartでCore Audio出力を48 kHz・16 bit・ステレオWAVに収録した。最初の本体音より0.500秒前を原点に、5 ms刻みの立ち上がりと60 ms窓の基音を照合した。3試行ともMIDI 67／60／63／65／69／71が−0.625／0.500／2.500／7.250／8.250／8.750秒に鳴った。ピックアップから本体8秒までの左右PCMはUIF-04-16と一致し、5小節の演奏区間全体も3試行でサンプル一致した。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-17/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-17/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-17/reopen.wav) · [検査コード](../../local/evidence/ui-fidelity/UIF-04-17/verify.py)

通常幅の画面ではElapsed／Offset 8.879／8.879秒で第5小節に赤い位置線があった。3試行とも15360 ticks・10.000秒で自然終了し、緑の再生ボタンと先頭の位置線・Offset 0に戻った。通常幅の演奏SMFはPPQ 768。末尾2音のNote Onは13632／14400 ticks、各Note Offは144 ticks後。終端は16320 ticksでピックアップの960 ticksを含む。GUIの収録はMacの代替音源を使用した。実音の録音・聴取と物理MIDIは未実施。[第5小節の再生画面](../../local/evidence/ui-fidelity/UIF-04-17/main-playing.jpg) · [900 ptの終了画面](../../local/evidence/ui-fidelity/UIF-04-17/narrow-ended.jpg) · [演奏SMF](../../local/evidence/ui-fidelity/UIF-04-17/main.mid)

5小節への変更と末尾2音の発音を現行実装で受け入れた。Release CTest 145件が成功した。次は図26〜28に沿い、4小節に戻すと2音を保持したまま追加小節へ戻り、再び無音になることを確認する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-17/ctest-release.log)
