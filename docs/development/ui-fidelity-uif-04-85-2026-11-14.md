# UIF-04-85 無音125 BPMの先行再生からSegment1への切替

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `wavetempo-08-open-prime125.jpg` | SSBirdを開いた停止状態。Current TempoとTempo行は125.00、TimeSigは4/4、倍率はx100%。位置線は先頭。 |
| `wavetempo-13-after125-100-prime-playing.jpg` | SSBirdの再生中も両方のテンポ表示は125.00。位置線が進み、ElapsedとOffsetはともに1.600秒。 |
| `wavetempo-13-after125-100-prime-ended.jpg` | SSBirdは1.930秒で自然終了。位置線は先頭、Offsetは0、Current Tempoは125.00。 |
| `wavetempo-13-after125-100-target-late.jpg` | Segment1へ切替後の再生。Current Tempoは空欄。第二小節の末尾付近に位置線があり、第三小節の選択はWave 00:04.250。Elapsed／Offsetは3.665／3.816秒。 |
| `wavetempo-13-after125-100-target-ended.jpg` | Segment1は5.768秒で自然終了。位置線とOffsetは先頭へ戻り、第三小節の選択とWave 00:04.250を保持。 |

原版ではSSBirdの自然終了後、WindowメニューでSegment1に戻り、Play From Startで試聴した。録音解析では3音の間隔は1.920秒。原版の発音間隔は調査記録から採った。[原版調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-context.md#直前に再生した-tempo-track) · [原版5枚](../../local/evidence/ui-fidelity/UIF-04-85/original.jpg) · [原版の時刻欄](../../local/evidence/ui-fidelity/UIF-04-85/original-status.jpg)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Release。同じプロセスとProjectで1280×828 pt、次いで900×828 ptを照合した。Segment1の第三小節のWaveを選択してから、x100%有効で無音のSSBirdを先頭から再生した。SSBirdのCurrent TempoとTempo行は125.00、TimeSigは4/4。両幅で3,072 ticks・1.920秒で自然終了した。Core Audio callbackの観測では出力ピークは0で、WaveとDLSの発音フレームは増えなかった。[SSBirdの停止時](../../local/evidence/ui-fidelity/UIF-04-85/main-prime-ready.jpg) · [SSBirdの自然終了](../../local/evidence/ui-fidelity/UIF-04-85/main-prime-ended.jpg) · [試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-85/fixture.cpp)

両幅でWindowメニューのSegment1を選ぶとPrimaryが切り替わり、Current Tempoは空欄になった。第三小節のWave 00:04.250とクリック位置のOffset 4.822秒は保持された。Play From Startで位置線が先頭から進み、実効125 BPMで再生した。再生中のOffsetはElapsedの125÷120倍。終了すると位置線とOffsetは先頭へ戻り、Wave選択は残った。[Windowメニュー](../../local/evidence/ui-fidelity/UIF-04-85/main-window-menu.jpg) · [切替直後](../../local/evidence/ui-fidelity/UIF-04-85/main-window-selected.jpg) · [再生中のテンポ欄と位置線](../../local/evidence/ui-fidelity/UIF-04-85/playing-comparison.jpg)

| 幅 | Segment1再生中のElapsed／Offsetの例 | 発音間隔 | 自然終了 |
| --- | ---: | ---: | ---: |
| 1280 pt | 3.637／3.789秒 | 92,160フレーム（1.920秒） | 5.760秒 |
| 900 pt | 3.584／3.733秒 | 92,160フレーム（1.920秒） | 5.760秒 |

48 kHz・16-bitステレオの演奏収録WAVで3音を検出した。第一音の検出点から第三音の0.500秒後までのPCMは両幅でバイト一致した。素材6ファイルとReleaseバイナリのSHA-256が一致し、Release CTest 145件が成功した。[900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-04-85/narrow-target-ended.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-85/ax.json) · [WAVとcallbackの照合](../../local/evidence/ui-fidelity/UIF-04-85/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-85/ctest-release.log)

先行再生からの切替とテンポ引継ぎを現行実装で受入。折りたたみWave行はMacでラベル付きの矩形、原版で波形を表示する。収録には440 Hzの合成Waveを使い、原版PCMとの比較と音響録音・聴取は未実施。
