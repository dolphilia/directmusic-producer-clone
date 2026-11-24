# UIF-04-12 After Prepare Timeでの先頭再生

## 原版と比較素材

O。SEG-10の録音比較と図10〜13を確認した。原版はImmediate・Start 0・Repeat 0で、Quick Responseでは本体のMIDI 60だけ、After Prepare TimeではMIDI 67、73、60の順に鳴った。After Prepare Timeでの間隔は0.500秒と0.625秒。図11・13の終了時はElapsed 8.004秒／8.002秒、Offset 0。Windows側のWAVと入力SGPはチェックアウトに含まれていない。[原版の録音比較](../../legacy/windows/docs/analysis/original-gui/seg-10-boundary-prepare-time.md#先頭再生の録音比較) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-12/original.sha256)

L。UIF-02-06で採取した4小節・4/4・120 BPMの2文書Projectを再利用した。PChannel 1の3音は −960／−192／+768 clocks、長さ96／96／191、Velocity 100。両条件のSegment1は `segh` のTimingビットだけが異なり、Quick Responseは `0x20`、After Prepare Timeは `0x420`。原版はそれぞれ `0x0` と `0x400`。UIF-04-11で原版と同じ `0x400` を保存した6音素材も再生した。全比較素材のPRO・SGPは試行前後でバイト一致した。[UIF-02-06の入力と録音](ui-fidelity-uif-02-06-2026-11-13.md) · [素材のSHA-256](../../local/evidence/ui-fidelity/UIF-04-12/input.sha256)

## 実装

L。Play From StartでStartが0、かつAfter Prepare Timeのとき、Sequenceの負時刻ノートを本体より前に送る。先頭のBandのプログラム・移調・DLS経路を使い、0をまたぐ音は発音済みのノートとして消音時刻まで保持する。本体の時刻、Elapsed、Offsetは0から進み、準備中の停止では残りのピックアップを取り消す。通常のPlay、非ゼロのStart、ループ折り返し、範囲WAVは従来の本体イベントを使う。カウントインを使うときは、その後にピックアップが続く。[Transportの入口](../../apps/desktop/src/Main.cpp#L754) · [Sequenceの準備](../../apps/desktop/src/playback/SegmentPlayback.cpp#L237) · [再生計画とレンダリング](../../modules/engine/src/renderer.cpp)

I。準備区間は最初の対象ノートの時刻から開始する。原版の操作要求からの絶対遅延と、ピックアップ中の位置線は比較資料から確定できないため、Macは準備中に位置線と時刻表示を本体先頭に置く。TransitionとSecondaryからの起動は別ケース。

## Releaseでの照合

Play From Startを使い、48 kHzのCore Audio出力をWAVに収録した。最初の本体音MIDI 60の立ち上がりより0.500秒前を原点にし、5 ms単位の検出と48 ms窓の基音で音を判定した。アプリの演奏MIDI収録でもAfter Prepare TimeのNote On／Offと終了を独立照合した。通常幅では再生中の赤い停止ボタン・位置線と、自然終了後の緑の再生ボタン・先頭位置を確認。採取画面のMacは収録ツールバーを表示し、子窓の配置とTimelineの行高に原版との差がある。[原版とMacの画面](../../local/evidence/ui-fidelity/UIF-04-12/screen-comparison.png) · [PCM・SMF・callbackの検査](../../local/evidence/ui-fidelity/UIF-04-12/verification.json)

| 試行 | 発音時刻と停止 |
| --- | --- |
| Quick Response | MIDI 60が +0.500秒。−0.625秒と −0.125秒の前後は無音。8.000秒で自然終了し、Offset 0。[WAV](../../local/evidence/ui-fidelity/UIF-04-12/quick.wav) |
| After Prepare Time | MIDI 67、73、60が −0.625、−0.125、+0.500秒。演奏SMFのNote Onは収録開始から0、768、1728 ticks、Note Offは96、864、1919 ticks。8.000秒で自然終了し、Offset 0。[WAV](../../local/evidence/ui-fidelity/UIF-04-12/prepare.wav) · [SMF](../../local/evidence/ui-fidelity/UIF-04-12/prepare.mid) |
| UIF-04-11の6音 | MIDI 67、60、63、65が −0.625、+0.500、+2.500、+7.250秒。末尾の8.250秒と8.750秒の前後は無音。8.000秒で自然終了。[WAV](../../local/evidence/ui-fidelity/UIF-04-12/six.wav) |
| 900 pt・別起動 | 最初のピックアップの直後にStop Immediatelyを押し、本体時刻0で停止。2音目と本体は無音。先頭から再開すると3音が揃い、8.000秒で自然終了した。[停止画面](../../local/evidence/ui-fidelity/UIF-04-12/stop-narrow.jpg) · [WAV](../../local/evidence/ui-fidelity/UIF-04-12/stop.wav) · [callback](../../local/evidence/ui-fidelity/UIF-04-12/stop-series.jsonl) |
| 本体範囲WAV | 0〜12288 ticksの両設定のWAVはバイト一致。384,000フレーム中、+0.500秒のMIDI 60だけを確認した。[SHA-256](../../local/evidence/ui-fidelity/UIF-04-12/range.sha256) |

新しい `transport_pickups` は、初期BandとDLS経路、0をまたぐ音の連続性とMIDI消音、準備中・本体直前の停止、非ゼロStart、有限ループ、再生計画の更新、カウントインを検査する。ReleaseのCTest 145件とcore ASan／UBSanの144件が成功した。候補ZIPを展開し、本体の一致と、展開版から2回の先頭再生・停止をCore Audio callbackで確認した。[回帰試験](../../tests/transport_tests.cpp#L108) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-12/ctest-release.log) · [ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-12/ctest-asan.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-12/release.sha256) · [展開版の診断](../../local/evidence/ui-fidelity/UIF-04-12/package-audio-probe.json)

Start 0のPlay From Startを修正して受け入れ、UIF-02-06とUIF-04-11のピックアップ未発音を解消した。GUIの録音は内蔵代替音源を使用した。実音の録音・聴取と物理MIDIは未実施。次は原版の図7〜10に沿って、ピックアップ付きの全区間Repeat 1を画面・保存・収録で照合する。
