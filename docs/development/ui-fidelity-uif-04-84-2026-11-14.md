# UIF-04-84 無音90 BPMの先行再生からSegment1への切替

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `wavetempo-06-open-prime90.jpg` | BGDawnを開いた停止状態。Current TempoとTempo行は90.00。TimeSigは4/4、倍率はx100%、位置線は先頭。 |
| `wavetempo-12-after90-100-prime-playing.jpg` | BGDawnの再生中も両方のテンポ表示は90.00。位置線が進み、Elapsed／Offsetは1.918／1.917秒。 |
| `wavetempo-12-after90-100-prime-ended.jpg` | BGDawnは2.670秒で自然終了。位置線は先頭、Offsetは0、Current Tempoは90.00。 |
| `wavetempo-12-after90-100-target-late.jpg` | Segment1へ切替後の再生。Current Tempoは空欄、第二小節に赤い位置線、第三小節の選択はWave 00:04.250。Elapsed／Offsetは3.681／2.761秒。 |
| `wavetempo-12-after90-100-target-ended.jpg` | Segment1は8.009秒で自然終了。位置線とOffsetは先頭へ戻り、第三小節の選択とWave 00:04.250を保持。 |

原版では、BGDawnの自然終了後にWindowメニューでSegment1に戻り、Play From Startで試聴した。録音解析では3音の間隔は2.667秒。原版の発音間隔は調査記録から採った。[原版調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-context.md#直前に再生した-tempo-track) · [原版5枚](../../local/evidence/ui-fidelity/UIF-04-84/original.jpg) · [原版の時刻欄](../../local/evidence/ui-fidelity/UIF-04-84/original-status.jpg)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Release。同じプロセスとProjectで1280×828 pt、次いで900×828 ptを照合した。Segment1の第三小節のWaveを選択してから、x100%有効で無音のBGDawnを先頭から再生した。BGDawnのCurrent TempoとTempo行は90.00、TimeSigは4/4。両幅で3,072 ticks・2.667秒で自然終了し、Core Audio callbackの観測で出力ピークは0、Wave・DLSの発音フレームの増加はなかった。[BGDawnの再生](../../local/evidence/ui-fidelity/UIF-04-84/main-prime-playing.jpg) · [BGDawnの自然終了](../../local/evidence/ui-fidelity/UIF-04-84/main-prime-ended.jpg) · [試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-84/fixture.cpp)

両幅でWindowメニューのSegment1を選ぶと、Primaryが切り替わり、Current Tempoは空欄、第三小節のWave 00:04.250とクリック位置のOffset 4.822秒が戻った。Play From Startで先頭から再生すると、Waveの選択を保ったまま赤い位置線が進んだ。Core Audio callbackの実効テンポは90 BPMで、再生中のOffsetはElapsedの75％。自然終了で位置線と表示上のOffsetは先頭の0に戻った。[Windowメニュー](../../local/evidence/ui-fidelity/UIF-04-84/main-window-menu.jpg) · [切替直後](../../local/evidence/ui-fidelity/UIF-04-84/main-window-selected.jpg) · [再生時のテンポ欄と位置線](../../local/evidence/ui-fidelity/UIF-04-84/playing-comparison.jpg)

| 幅 | Segment1再生中のElapsed／Offsetの例 | 発音間隔 | 自然終了 |
| --- | ---: | ---: | ---: |
| 1280 pt | 3.659／2.744秒 | 128,000フレーム（2.667秒） | 8.000秒 |
| 900 pt | 3.595／2.696秒 | 128,000フレーム（2.667秒） | 8.000秒 |

48 kHz・16-bitステレオの演奏収録WAVで3音を検出した。第一音の検出点から第三音の0.500秒後までのPCMは両幅で一致した。素材6ファイルとReleaseバイナリのSHA-256が一致し、Release CTest 145件が成功した。[900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-04-84/narrow-target-ended.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-84/ax.json) · [WAVとcallbackの照合](../../local/evidence/ui-fidelity/UIF-04-84/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-84/ctest-release.log)

先行再生からの切替とテンポ引継ぎを現行実装で受入。折りたたみWave行はMacでラベル付きの矩形、原版で波形を表示する。収録には440 Hzの合成Waveを使い、原版PCMとの比較と音響録音・聴取は未実施。
