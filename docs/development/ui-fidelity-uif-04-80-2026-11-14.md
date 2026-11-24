# UIF-04-80 先行テンポと明示Tempo TrackのあるWave文書

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `wavetempo-16a-explicit-wave-static.jpg` | 4/4・3小節のBGNight。Current TempoとTempo行は90.00。第三小節のWaveは赤く、Wave 00:05.666、停止中のOffsetは6.277秒。 |
| `wavetempo-17-explicit90-enabled150-target-late.jpg` | SSBirdの先行再生後、BGNightをx150%で再生。両方のテンポ表示は90.00。Elapsed 3.617秒、Offset 5.423秒。 |
| `wavetempo-17-explicit90-enabled150-target-ended.jpg` | x150%で自然終了。Elapsed 5.348秒、Offset 0。第三小節のWave選択が残る。 |
| `wavetempo-19a-set100-dialog.jpg` | Alternate Tempoで100を入力し、通常倍率に戻す。 |
| `wavetempo-19-explicit90-100-target-late.jpg` | x100%で再生。両方のテンポ表示は90.00。Elapsed 3.632秒、Offset 3.631秒。 |
| `wavetempo-19-explicit90-100-target-ended.jpg` | x100%で自然終了。Elapsed 8.002秒、Offset 0。Wave 00:05.666。 |

原版の収録では3件のWaveがx150%で1.778秒間隔、x100%で2.667秒間隔。原版の録音ファイルはcheckoutに含まれていないため、原版の値は調査記録から採った。[原版の明示Tempo](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-context.md#明示した-tempo-project-の再読込-数値編集) · [原版6枚](../../local/evidence/ui-fidelity/UIF-04-80/original.jpg) · [画像のSHA-256](../../local/evidence/ui-fidelity/UIF-04-80/original.sha256)

## Macでの照合

L。macOS 15.6.1、Retina 2×、Release。同じプロセスとProjectで1280×828 ptのx150%を先に照合し、900×828 ptに縮めてAlternate Tempoをx100%へ戻した。両条件で4/4・1小節の無音SSBirdを自然終了まで再生した直後、BGNightの第三小節のWaveを選択した状態でPlay From Startを実行した。BGNightは4/4・3小節で、440 Hzの同じ試験Waveを384／3456／6528 tickに配置した。演奏を48 kHz・16-bit・ステレオWAVに収録した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-80/fixture.cpp) · [100％の入力](../../local/evidence/ui-fidelity/UIF-04-80/restore-100-dialog.jpg)

| 幅と倍率 | SSBirdの実効BPM／自然終了 | BGNightの実効BPM | 発音間隔 | BGNightの自然終了 | 再生中のElapsed／Offsetの例 |
| --- | --- | ---: | ---: | ---: | ---: |
| 1280 pt、x150%・有効 | 187.5／1.280秒 | 135 | 85,333フレーム（1.778秒） | 5.333秒 | 3.125／4.688秒 |
| 900 pt、x100%・有効 | 125／1.920秒 | 90 | 128,000フレーム（2.667秒） | 8.000秒 | 3.136／3.136秒 |

SSBirdのCurrent Tempoは両条件で125.00。BGNightでは両条件でCurrent TempoとTempo行に文書の90.00を表示し、第三小節の選択はWave 00:05.666を保った。赤い位置線は再生に追従し、自然終了で先頭に戻り、表示上のOffsetも0に戻った。収録WAVでは両条件の3音を検出し、すべて約440 Hzだった。再生中の時刻と自然終了はCore Audio callbackの計測値でも確認した。[x150%の再生](../../local/evidence/ui-fidelity/UIF-04-80/night-150-playing.jpg) · [x100%の再生](../../local/evidence/ui-fidelity/UIF-04-80/night-100-playing.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-80/ax.json) · [WAVとcallbackの照合結果](../../local/evidence/ui-fidelity/UIF-04-80/verification.json)

先行再生後の明示Tempo、倍率、再生時刻は現行実装で受入。停止中のWave選択は[UIF-04-78](ui-fidelity-uif-04-78-2026-11-14.md)と同じ差が残る。Macでは項目をクリックしても編集カーソルが先頭に留まるため、原版画像のOffset 6.277秒に対して0だった。合成Waveを使用し、原版PCMとの照合と音響録音・聴取は未実施。試験素材6ファイルとReleaseバイナリのSHA-256は一致し、Release CTest 145件成功。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-80/ctest-release.log)
