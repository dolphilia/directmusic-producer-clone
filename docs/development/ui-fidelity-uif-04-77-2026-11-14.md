# UIF-04-77 再起動後のTempo TrackのないSegmentの初回再生

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `waverestart-12-first-start.jpg` | x100%の別起動。折りたたまれたProject、編集画面なし、灰色の120。 |
| `waverestart-14-restart-target.jpg` | Segment1だけを開くとCurrent Tempoは空欄。TimeSig 4/4と3件のWave。 |
| `waverestart-15-restart-selected.jpg` | 第三小節のWaveを選択。赤い波形とWave 00:04.250を表示。 |
| `waverestart-first-new-100-playing.jpg`、`waverestart-first-new-100-middle.jpg` | 赤い再生位置線が進む。Current Tempoは空欄。経過約0.355秒と3.746秒の画面でOffsetはElapsedと同じか1 ms差。 |
| `waverestart-first-new-100-ended.jpg` | x100%で自然終了。Elapsed 6.006秒、Offset 0、再生位置線が先頭へ戻る。 |
| `waverestart-first-new-after-150-playing.jpg`、`waverestart-first-new-after-150-ended.jpg` | 別起動でx150%を表示したまま初回再生。再生中はCurrent Tempoが空欄でElapsed 1.497秒、Offset 1.496秒。自然終了は6.006秒。 |

原版の録音解析では両倍率とも3音の間隔が2.000秒、実効120 BPM相当。元の録音ファイルは手元になく、掲載画像と解析表を照合した。[原版の初回再生と録音解析](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-restart.md#録音による照合) · [原版8枚](../../local/evidence/ui-fidelity/UIF-04-77/original.jpg)

変更前のMacではx150%がTempo TrackのないSegment1にもかかり、再生中のCurrent Tempoは120.00、実効180 BPMで4.000秒で自然終了した。初回のPrimary再生では、準備した文書にローカルテンポがない場合に初期の120 BPMを使う。再生中のCurrent Tempoは実際に鳴っている文書を基準にし、Tempo Trackのない通常再生では空欄とする。選択中の倍率はツールバーに表示する。[変更前の自然終了](../../local/evidence/ui-fidelity/UIF-04-77/before-ended.jpg) · [Transportの実装](../../apps/desktop/src/Main.cpp)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Releaseの1280×828 ptと900×828 pt。前ケースの代替Projectで、Tempo Trackのない4/4・3小節・反復なしのSegment1に、物理開始384／3456／6528 tickで440 HzのWaveを3件配置。別PIDで起動するたびに、先行再生なしでSegment1だけを開き、第三小節のWaveを選んでPlay From Start。演奏ミックスを48 kHz・16-bit・ステレオWAVに収録した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-77/fixture.cpp)

| Macの条件 | 実効BPM | Waveの発音間隔 | 自然終了 |
| --- | ---: | ---: | ---: |
| 1280 pt・x100% | 120 | 2.000秒／2.000秒 | 6.000秒 |
| 1280 pt・x150% | 120 | 2.000秒／2.000秒 | 6.000秒 |
| 900 pt・x150% | 120 | 2.000秒／2.000秒 | 6.000秒 |

全条件で、再生中のCurrent Tempoは空欄、選択欄はWave 00:04.250。OffsetはElapsedと同じ速さで進み、自然終了で先頭・Offset 0へ戻った。第一音の検出点から4.500秒のステレオPCMは3条件でバイト一致した。適用範囲を通常のPrimary再生に絞った最終ビルドでも1280 pt・x150%を再収録し、同じ結果を確認した。対照のBGDawnはx150%で譜面上90.00、実効135 BPM、自然終了1.778秒。[1280 ptの再生中](../../local/evidence/ui-fidelity/UIF-04-77/final-150-playing.jpg) · [900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-04-77/narrow-150-ended.jpg) · [演奏WAVの検査](../../local/evidence/ui-fidelity/UIF-04-77/verification.json)

初回再生を修正して受入。原版のWave素材の音色と音響録音・聴取は未照合。MacではWaveをクリックしても編集カーソルは先頭に留まり、停止中のOffsetは0。Projectと素材4ファイルのSHA-256は一致した。Release CTest 145件成功。同じプロセス内で先行再生したテンポの引継ぎはUIF-04-78へ進む。[操作記録](../../local/evidence/ui-fidelity/UIF-04-77/ax.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-77/ctest-release.log)
