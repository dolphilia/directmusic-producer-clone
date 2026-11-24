# UIF-04-78 先行再生したTempo Trackからの引継ぎ

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `waverestart-05-prime90.jpg`、`waverestart-06-prime90-playing.jpg`、`waverestart-07-prime90-ended.jpg` | x100%のBGDawn。Tempo行とCurrent Tempoは90.00。位置線が進み、2.678秒で自然終了。 |
| `waverestart-09-before-exit-selected.jpg` | 同じプロセスでSegment1を開き、第三小節のWaveを選択。Current Tempoは空欄、Wave 00:04.250。 |
| `waverestart-before-exit-100-middle.jpg`、`waverestart-before-exit-100-ended.jpg` | x100%のSegment1。Elapsed 5.950秒、Offset 4.462秒。8.011秒で自然終了し、Offsetは0。 |
| `waverestart-44-prime-new-alt150-playing.jpg`、`waverestart-45-prime-new-alt150-ended.jpg` | 別起動後のx150%でBGDawn。Current Tempoは90.00。1.789秒で自然終了。 |
| `waverestart-new-after-prime-150-playing.jpg`、`waverestart-new-after-prime-150-ended.jpg` | 同じプロセスのSegment1。Current Tempoは空欄。Elapsed 1.641秒、Offset 1.845秒。5.345秒で自然終了。 |

原版の録音解析表では、Segment1の発音間隔はx100%で2.667秒、x150%で1.778秒。原版WAV本体は未入手。[原版の再生と録音解析](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-restart.md#録音による照合) · [原版10枚](../../local/evidence/ui-fidelity/UIF-04-78/original.jpg)

変更前のMacは、BGDawnをx150%で1.778秒で再生したあとも、Segment1が実効120 BPM・6.000秒だった。再生エンジンは、PrimaryのTempoイベントを実際に再生した時点の倍率込みBPMを保持する。TempoがないPrimaryはその値を再生に使い、画面のOffsetとWaveの時刻には文書の既定120 BPMを使う。先行テンポがない新しいプロセスは120 BPMから開始する。複数のTempoイベントがある場合に最後に実際に再生したテンポを保持すること、開くだけでは更新しないこと、引継ぎ時に倍率を再適用しないことをCTestで確認した。[変更前の自然終了](../../local/evidence/ui-fidelity/UIF-04-78/before-target-ended.jpg) · [レンダラーの実装](../../modules/engine/src/renderer.cpp) · [Transportの実装](../../apps/desktop/src/Main.cpp)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 pt。無音のBGDawnは4/4・1小節・90 BPM。Segment1はTempo Trackなしの4/4・3小節で、384／3456／6528 tickに440 HzのWaveを配置。各プロセスでBGDawnを自然終了まで再生してから、Segment1の第三小節を選び、Play From Startで再生。48 kHz・16-bit・ステレオWAVに演奏を収録した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-78/fixture.cpp)

| Macの条件 | BGDawn自然終了 | Segment1実効BPM | 発音間隔 | Segment1自然終了 |
| --- | ---: | ---: | ---: | ---: |
| 1280 pt・x100% | 2.667秒 | 90 | 128,000フレーム（2.667秒） | 8.000秒 |
| 1280 pt・x150% | 1.778秒 | 135 | 85,333フレーム（1.778秒） | 5.333秒 |
| 900 pt・x150% | 1.778秒 | 135 | 85,333フレーム（1.778秒） | 5.333秒 |

BGDawnのCurrent TempoとTempo行は90.00。Segment1では再生中もCurrent Tempoが空欄で、Wave 00:04.250を表示。Elapsed 3.136秒のときOffsetは90 BPMで2.352秒、135 BPMで3.528秒だった。両条件で自然終了後に先頭へ戻り、画面のOffsetは0。WAVの3音は全条件で約439.93 Hz。別プロセスでx150%のまま最初にSegment1を再生すると、120 BPM・6.000秒で自然終了した。[x100%の再生中](../../local/evidence/ui-fidelity/UIF-04-78/prime-100-target-playing.jpg) · [x150%の再生中](../../local/evidence/ui-fidelity/UIF-04-78/prime-150-target-playing.jpg) · [900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-04-78/narrow-150-target-ended.jpg) · [WAVの独立検査](../../local/evidence/ui-fidelity/UIF-04-78/verification.json)

先行テンポの引継ぎを修正して受入。MacではWaveの選択で編集カーソルを移動しないため、停止中のOffsetは先頭の0だった。素材4ファイルのSHA-256は一致。Release CTest 145件とcore ASan／UBSan 144件成功。音響録音・聴取と原版のPCM比較は未実施。次のUIF-04-79では先行再生と倍率切替の順序を照合する。[操作記録](../../local/evidence/ui-fidelity/UIF-04-78/ax.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-78/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-78/ctest-asan.log)
