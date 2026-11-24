# UIF-04-11 ピックアップ付きSegmentのRepeat 0と自然終了

## 原版と比較素材

O。コミット `4eb8218` のSEG-10・12本文と図1〜6を確認した。ピアノロールには左の灰色の小節に1音、本体の4小節に3音、右の灰色の小節に2音がある。Lengthは4小節、Extension bars 1、Display pick-up barオン。BoundaryはImmediate、本文の保存値はAfter Prepare Time（`0x400`）。LoopはRepeat 0、Infiniteオフ、音楽時刻の両端点は無効。Play From Startではピックアップと本体が鳴り、第4小節の後に再生ボタンと位置線が先頭の状態に戻る。終了表示はElapsed 8.003秒、Offset 0。Windows側の入力SGPとWASAPI録音はチェックアウトに含まれていない。[原版の図1〜6と録音結果](../../legacy/windows/docs/analysis/original-gui/seg-10-extra-bar-playback.md#repeat-0-と自然終了) · [参照資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-11/original.sha256)

L。4/4、120 BPM、PChannel 1、Band0のPiano 1、Marker Trackを持つ比較Projectを作った。6音の位置・音高・長さ144 clocks・Velocity 100を本文と揃えた。ピックアップのMIDI 67は論理位置0、Offset −960。Start、Loop Start、Loop End、Repeatを0、境界ビットを `0x400` にした。Macで新規作成したSequenceは `qExB` にExtension 1とPickup 1を保存する。原版の記録は `psqc` の各1。両形式で照合したのは設定値と音符の配置。5小節の対照は同じ音符を使い、末尾2音を本体に含めた。[比較素材の作成コード](../../local/evidence/ui-fidelity/UIF-04-11/prepare.cpp) · [4小節の読取結果](../../local/evidence/ui-fidelity/UIF-04-11/main-input.log) · [5小節の読取結果](../../local/evidence/ui-fidelity/UIF-04-11/control-input.log)

## 画面と保存

1280 ptと900 ptで、ピックアップ1音、本体3音、末尾2音と左右の灰色の小節を同時に表示した。通常幅でLengthとRepeat 0を開き、端点とリセットが無効であること、BoundaryがImmediate／After Prepare Timeであることを確認した。第4小節の位置線と、自然終了後に再生ボタン・先頭の位置線・Offset 0が戻ることを照合した。原版はTimingラジオがパネル下端で一部見切れ、比較したMacのBoundaryはTrackタブのある縦並びのコンボ表示。ピアノロールの行高、Band0名の省略、子窓とTransportの配置にも差がある。[原版とMacの6画面](../../local/evidence/ui-fidelity/UIF-04-11/screen-comparison.png) · [900 ptの終了画面](../../local/evidence/ui-fidelity/UIF-04-11/narrow-ended.jpg)

Macの保存後・別プロセスで再読込した4小節のSGPは元のファイルとバイト一致。Projectを保存すると子文書の参照日時だけが変わった。別起動で同じProjectのピックアップ、本体、末尾を表示し、再び8.000秒で自然終了した。[保存値と再生時系列の検査](../../local/evidence/ui-fidelity/UIF-04-11/verification.json) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-04-11/results.sha256)

## 発音と自然終了

Play From Startの出力をアプリのWave Captureで48 kHz・16 bit・ステレオPCMに収録した。原版と同じく、最初の本体音MIDI 60の立ち上がりより0.500秒前を原点にした。5 ms刻みで立ち上がりを検出し、60 msの窓で基音から音高を確認した。別起動の収録は本体の原点より1.010秒前から始まり、予定時刻の前20 msから後110 msまでを照合した。MacのPiano 1はこの素材では内蔵の代替音源で発音した（DLS発音フレーム0）。物理スピーカーの録音・聴取は未実施。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-11/main.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-11/reopen.wav) · [対照WAV](../../local/evidence/ui-fidelity/UIF-04-11/control.wav) · [PCMの検査コード](../../local/evidence/ui-fidelity/UIF-04-11/verify.py)

| MIDI | 4小節の原版 | 4小節のMac（別起動） | 5小節のMac |
| --- | ---: | ---: | ---: |
| 67 | −0.625秒 | 予定時刻のピーク0 | 収録開始前の予定時刻 |
| 60 | 0.500秒 | 0.500秒 | 0.500秒 |
| 63 | 2.500秒 | 2.500秒 | 2.500秒 |
| 65 | 7.250秒 | 7.250秒 | 7.250秒 |
| 69 | 検出なし | 8.250秒の前後でピーク0 | 8.250秒 |
| 71 | 検出なし | 8.750秒の前後でピーク0 | 8.750秒 |
| Elapsed | 8.003秒 | 8.000秒 | 10.000秒 |

4小節の通常幅・狭幅・別起動の3試行で、callbackは12288 ticksで自然終了した。画面のOffsetと編集カーソルは0に戻り、その後のcallbackのピークは0。Release本体のSHA-256はUIF-04-10の候補と一致し、既存CTest 144件が成功した。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-11/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-11/narrow-series.jsonl) · [別起動のcallback](../../local/evidence/ui-fidelity/UIF-04-11/reopen-series.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-04-11/ctest-release.log) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-10/release.sha256)

## 判定と再開条件

UIF-04-11はピックアップの発音を保留する。L。先頭再生は本体Startから開始し、レンダー計画は0以前で終わる音を取り除く。今回のMIDI 67は −960から −816 clocksまでに収まるため、After Prepare Timeを保存していても発音経路に入らない。今回の変更は検証と記録。次は先頭再生の準備区間を実装し、今回の6音とUIF-02-06のQuick Response／After Prepare Timeの対照で照合する。本体位置0をまたぐ音、ピックアップ中の停止、既存のStart・有限ループ・範囲書き出しも確認する。原版の絶対的な起動遅延は未観測。[先頭再生の入口](../../apps/desktop/src/Main.cpp#L754) · [再生計画のノート時刻処理](../../modules/engine/src/renderer.cpp#L809) · [UIF-02-06の録音比較](ui-fidelity-uif-02-06-2026-11-13.md)
