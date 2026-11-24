# UIF-04-79 先行再生とTempo Modifier切替の順序

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `wavetempo-14a-set150-dialog.jpg`、`wavetempo-14a-set150-applied.jpg` | 125 BPMの先行再生後にSegment1で150を入力。確定後はx150%で、選択中のWaveの位置とWave 00:04.250は同じ。 |
| `wavetempo-14-after125-150-target-late.jpg`、`wavetempo-14-after125-150-target-ended.jpg` | 後から150％にしたSegment1。Current Tempoは空欄、Elapsed 3.640秒、Offset 3.791秒。自然終了5.763秒。 |
| `wavetempo-15a-150-disabled.jpg`、`wavetempo-15-after125-disabled150-prime-ended.jpg`、`wavetempo-15-after125-disabled150-target-ended.jpg` | 無効化後もx150%。先行SSBirdは125.00の表示で1.934秒、Segment1は5.764秒で自然終了。 |
| `wavetempo-16b-150-enabled-before-prime.jpg`、`wavetempo-16-prime125-enabled150-prime-ended.jpg`、`wavetempo-16-prime125-enabled150-target-late.jpg`、`wavetempo-16-prime125-enabled150-target-ended.jpg` | 先に150％を有効にした条件。SSBirdの表示は125.00で自然終了1.290秒。Segment1はElapsed 3.619秒・Offset 5.654秒、自然終了3.846秒。 |
| `wavetempo-18a-disabled-after-prime.jpg`、`wavetempo-18-prime150-then-disable-target-late.jpg`、`wavetempo-18-prime150-then-disable-target-ended.jpg` | 150％で先行再生したあとに無効化。Segment1はElapsed 3.659秒・Offset 5.716秒で、自然終了3.843秒。 |

原版の録音解析では125 BPM相当の2条件で発音間隔1.920秒、187.5 BPM相当の2条件で1.280秒。元の録音ファイルは未入手。[原版の切替順序](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-context.md#alternate-tempo-を切り替える順序) · [原版画像1〜7](../../local/evidence/ui-fidelity/UIF-04-79/original-1.jpg) · [原版画像8〜14](../../local/evidence/ui-fidelity/UIF-04-79/original-2.jpg)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 pt。同じプロセス、同じProjectで4条件を順に試した。SSBirdは無音の4/4・1小節・125 BPM。Segment1はTempo Trackなしの4/4・3小節で、物理開始384／3456／6528 tickに440 Hzの試験Waveを配置した。第三小節のWaveを選び、Play From Startで再生して、48 kHz・16-bit・ステレオWAVに演奏ミックスを収録した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-79/fixture.cpp)

| SSBirdの再生時 | Segment1を再生する前 | SSBird自然終了 | Segment1実効BPM | 発音間隔 | Segment1自然終了 |
| --- | --- | ---: | ---: | ---: | ---: |
| x100%・有効 | 右クリックのAlternate Tempoで150を確定 | 1.920秒 | 125 | 1.920秒 | 5.760秒 |
| x150%・無効 | x150%・無効のまま | 1.920秒 | 125 | 1.920秒 | 5.760秒 |
| x150%・有効 | x150%・有効のまま | 1.280秒 | 187.5 | 1.280秒 | 3.840秒 |
| x150%・有効 | 左クリックで無効。900 ptで照合 | 1.280秒 | 187.5 | 1.280秒 | 3.840秒 |

SSBirdのCurrent TempoとTempo行は125.00。Segment1は4条件ともCurrent Tempoが空欄で、Wave 00:04.250を表示した。Offsetの進む速さはElapsedに対して125 BPMで125÷120、187.5 BPMで187.5÷120。自然終了で位置線とOffsetは先頭に戻った。収録WAVの発音間隔は125 BPMの両試行で92,160フレーム、187.5 BPMの両試行で61,440フレーム。第一音の検出点から第三音の0.500秒後までのPCMは同じ実効BPMの試行間でバイト一致した。音高は全12音で約440 Hz。[Mac比較画像](../../local/evidence/ui-fidelity/UIF-04-79/comparison.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-79/ax.json) · [WAVとcallbackの独立検査](../../local/evidence/ui-fidelity/UIF-04-79/verification.json)

UIF-04-78で実装した、再生時の実効テンポを保持する処理で4条件が一致し、現行実装で受入。比較に合成Waveを使用したため、原版PCMと音響録音・聴取は未照合。素材4ファイルのSHA-256は一致。Release CTest 145件成功。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-79/ctest-release.log)
