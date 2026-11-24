# UIF-05-21 ForwardでSegment1を先頭から自然終了まで再生する

## 原版の観測

O。DirectMusic Producer 5.3.0.900でForwardのOcarinaを割り当てたSegment1を、Play From Startから自然終了まで再生した画像3枚を目視した。120.00 BPM、x100%、C#7の3ノートとDLS Note Offを表示したまま、赤い位置線が1音目のNote Off直後の第1小節から、2音目のNote Off後の第3小節へ進む。Elapsed／Offsetは0.985／0.984秒、5.172／5.171秒。自然終了の画像では位置線が先頭に戻り、10.007／0.000秒を表示する。[原版の操作と時刻](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#同じノートと範囲で保存再生) · [1音目の後](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-forward-audio-playing.jpg) · [2音目の後](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-forward-audio-late.jpg) · [自然終了](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-forward-audio-ended.jpg)

## macOS Release版との照合

L。UIF-05-20の合成OcarinaとSegment1を複製し、macOS 15.6.1、Retina 2×で1280／900 ptの別プロセスを使った。画面は2560×1656／1800×1656 px。鍵盤のスクロール位置を35に保ち、C7の一つ上の青い3ノート、PChannel名Oboe、OcarinaとDLS Note Offを表示して再生した。WAV収録用にExport行を表示したため、そのぶんTimelineの開始位置は原版より下にある。両幅とも、最初と2音目のNote Off後に位置線が進み、停止操作なしで先頭へ戻った。位置線の赤い画素を抽出すると、980 ms前後は譜面先頭のx542から約70 px、5.16秒前後は約364 px進み、終了時はx542だった。状態取得と画像の取得は同じ時点とは限らず、位置線と表示時刻の照合には最大4 Retina pxの幅を持たせた。[1280 ptの1音目の後](../../local/evidence/ui-fidelity/UIF-05-21/main-early.jpg) · [1280 ptの2音目の後](../../local/evidence/ui-fidelity/UIF-05-21/main-late.jpg) · [900 ptの2音目の後](../../local/evidence/ui-fidelity/UIF-05-21/narrow-late.jpg) · [900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-05-21/narrow-ended.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-21/ax.json)

| 幅 | 1音目のNote Off後のElapsed／Offset | 2音目のNote Off後のElapsed／Offset | 自然終了のElapsed／Offset |
| --- | --- | --- | --- |
| 1280 pt | 1.013／1.013秒 | 5.152／5.152秒 | 10.000／0.000秒 |
| 900 pt | 0.992／0.992秒 | 5.163／5.163秒 | 10.000／0.000秒 |

1280 ptの2音目の画面は、最初の収録と同じ設定で再度先頭から再生したときに採取した。両幅の収録中の監視記録ではCore Audio callbackでDLSの346,797フレームを検出し、15,360 ticksと10.000秒で自然終了した。原版の終了表示との差は7 ms。Macでは120.00 BPM、4/4、5小節の長さをそのままElapsedに表示した。[1280 ptの監視記録](../../local/evidence/ui-fidelity/UIF-05-21/main-series.jsonl) · [900 ptの監視記録](../../local/evidence/ui-fidelity/UIF-05-21/narrow-series.jsonl)

D。48 kHz・16-bitステレオの演奏収録は、先頭と末尾の無音を除いた480,000フレームが両幅で一致し、別プロセスの範囲書き出しとも全PCMバイトが一致した。3音の開始は0.500／3.500／6.500秒。Note Offが0.875／5.000／8.250秒の各音で、直後から1.22秒後へ向けて50 ms窓のピークが低下した。3音目を例にすると、各窓（Note Offから0／0.25／0.65／1.0／1.22秒）のピークは16-bit整数値で531／417／242／87／2だった。合成PCMで再生と減衰を照合した。原版PCMとの相関、実音の録音・聴取は未実施。試験前後でDLP、SGP、PROは全バイト一致し、現行ReleaseのCTest 145件が成功した。[1280 ptの演奏WAV](../../local/evidence/ui-fidelity/UIF-05-21/outputs/main.wav) · [900 ptの演奏WAV](../../local/evidence/ui-fidelity/UIF-05-21/outputs/narrow.wav) · [範囲書き出し](../../local/evidence/ui-fidelity/UIF-05-21/outputs/offline.wav) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-21/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-21/ctest-release.log)

Play From Start、音域と位置線、自然終了、Forwardの減衰を現行実装で受入。次はLoop and Releaseを読み込んで同じ3ノートを再生する。
