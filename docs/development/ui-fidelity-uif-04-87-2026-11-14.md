# UIF-04-87 終了前にx150%で先行再生した後のWave試聴

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `waverestart-31-prime90-alt150-playing.jpg` | 無音のBGDawnをx150%で再生中。Current TempoとTempo行は90.00、TimeSigは4/4。Elapsed／Offsetは1.400／2.100秒。 |
| `waverestart-32-prime90-alt150-ended.jpg` | BGDawnは1.780秒で自然終了。Current Tempoは90.00、位置線とOffsetは先頭。 |
| `waverestart-before-exit-150-playing.jpg` | Segment1はCurrent Tempoが空欄、x150%。第三小節の選択はWave 00:04.250。Elapsed／Offsetは0.304／0.342秒。 |
| `waverestart-before-exit-150-ended.jpg` | Segment1は5.336秒で自然終了。位置線とOffsetが先頭へ戻り、第三小節のWave選択は残る。 |

原版の録音解析では、Segment1の3音の間隔は1.778秒で135 BPM相当。原版の測定値は調査記録から採った。[原版調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-restart.md#x150の設定と初回再生) · [原版4枚](../../local/evidence/ui-fidelity/UIF-04-87/original.jpg) · [原版の時刻欄](../../local/evidence/ui-fidelity/UIF-04-87/original-status.jpg)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Release。同じプロセスとProjectで1280×828 ptと900×828 ptを順に試した。Segment1の第三小節のWaveを選択してから、BGDawnで倍率ボタンを右クリックし、Alternate Tempoの150を通常幅はOK、狭幅はReturnで確定した。どちらもx150%有効の状態から、4/4・1小節の無音BGDawnを先頭から再生した。Current TempoとTempo行は90.00、実効135 BPMで3,072 ticks・1.778秒で自然終了した。Core Audio callbackの観測では出力ピークは0、WaveとDLSの発音フレームは増えなかった。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-87/fixture.cpp) · [Alternate Tempo](../../local/evidence/ui-fidelity/UIF-04-87/main-alternate.jpg) · [BGDawnの再生と自然終了](../../local/evidence/ui-fidelity/UIF-04-87/main-prime-ended.jpg)

WindowメニューからSegment1に戻ると、Current Tempoは空欄、第三小節のWave 00:04.250とクリック位置のOffset 4.822秒が戻った。Play From Startで位置線が先頭から進み、Core Audio callbackでは先行再生の135 BPMを引き継いだ。再生中のOffsetはElapsedの1.125倍。自然終了で位置線と表示上のOffsetが先頭に戻り、第三小節の選択は残った。[切替直後](../../local/evidence/ui-fidelity/UIF-04-87/main-window-selected.jpg) · [再生中のテンポ欄と位置線](../../local/evidence/ui-fidelity/UIF-04-87/playing-comparison.jpg)

| 幅 | Segment1再生中のElapsed／Offsetの例 | 収録WAVの発音間隔 | 自然終了 |
| --- | ---: | ---: | ---: |
| 1280 pt | 0.459／0.516秒 | 85,333フレーム（1.778秒） | 5.333秒 |
| 900 pt | 0.448／0.504秒 | 85,333フレーム（1.778秒） | 5.333秒 |

48 kHz・16-bitステレオの演奏WAVで3音を検出した。第一音の検出点から第三音の0.500秒後までのPCMは両幅でバイト一致した。Projectを開いたまま通常終了し、試験設定に倍率1.5・有効とProjectのパスが残った。素材6ファイルとReleaseバイナリのSHA-256が一致し、Release CTest 145件が成功した。[900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-04-87/narrow-target-ended.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-87/ax.json) · [WAVとcallbackの照合](../../local/evidence/ui-fidelity/UIF-04-87/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-87/ctest-release.log)

通常終了前のテンポ引継ぎを現行実装で受入。折りたたみWave行はMacでラベル付きの矩形、原版で波形を表示する。Macの演奏収録は440 Hzの合成Waveを使い、原版PCMとの比較と音響録音・聴取は未実施。
