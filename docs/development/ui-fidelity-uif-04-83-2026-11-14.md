# UIF-04-83 先行再生のないSegment1の選択時刻と初回試聴

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `wavetempo-03-no-tempo-target.jpg` | Segment1はTimeSig 4/4と3件のWave。Current Tempoは空欄、位置線は先頭、ElapsedとOffsetは0。 |
| `wavetempo-04-first-item-static.jpg` | 最初のWaveが赤くなり、位置線はクリック位置。Wave 00:00.250、Offset 0.625秒。 |
| `wavetempo-05-third-item-static.jpg` | 第三小節のWaveだけが赤くなり、位置線が移動。Wave 00:04.250、Offset 4.817秒。 |
| `wavetempo-10-alternate-initial.jpg` | Alternate Tempoは100％。背後のWave選択と位置線、Offset 4.817秒を保持。 |
| `wavetempo-11-initial100-target-late.jpg` | 先頭からの初回再生。位置線は第二小節、Wave 00:04.250を保持。ElapsedとOffsetは約3.65秒。 |
| `wavetempo-11-initial100-target-ended.jpg` | 6.010秒で自然終了。位置線とOffsetは先頭に戻り、第三小節のWave選択を保持。 |

原版調査ではTempo Trackのある文書を最初に開き、その文書の再生前にSegment1を試聴した。収録した3音の間隔は2.000秒。原版の音声値は調査記録から採った。[原版調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-context.md#試験素材と初期表示) · [原版6枚](../../local/evidence/ui-fidelity/UIF-04-83/original.jpg) · [原版の時刻表示](../../local/evidence/ui-fidelity/UIF-04-83/original-status-detail.png)

## 修正とMacでの照合

修正前はWaveを選ぶと赤くなり、Wave欄に開始時刻が出る一方、位置線とOffsetは先頭のままだった。Wave項目を修飾キーなしでクリックしたときに、押下点の時刻へ編集カーソルを移すようにした。Wave欄は項目の開始時刻、Offsetは編集カーソルの時刻を示す。クリックとドラッグの判定をマウス解放時に行い、Wave移動と長さ変更の既存処理を使う。[位置線の変更前後](../../local/evidence/ui-fidelity/UIF-04-83/selection-comparison.jpg) · [Timelineの処理](../../apps/desktop/src/editors/Timeline.cpp)

L。macOS 15.6.1、Retina 2×、Release。1280×828 ptと900×828 ptはそれぞれ新しいプロセスで起動した。通常幅では90 BPMのBGDawn、狭幅では125 BPMのSSBirdを開き、Playを押さずにSegment1へ切り替えた。Segment1はTempo Trackなしの4/4・3小節で、440 Hzの同じ合成Waveを384／3456／6528 ticksに配置した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-83/fixture.cpp)

| 両幅での操作 | 選択表示 | 位置線／Offset |
| --- | --- | --- |
| 最初のWaveをクリック | 赤い選択、Wave 00:00.250 | 976 ticks、0.635秒 |
| 第三小節のWaveをクリック | 赤い選択、Wave 00:04.250 | 7408 ticks、4.822秒 |
| Alternate Tempoを100％で閉じる | 通常幅はEsc、狭幅はOK。第三小節の選択を保持 | 7408 ticks、4.822秒 |
| Play From Start | 第三小節の選択を保持し、位置線が先頭から進む | 再生中のElapsedとOffsetは同じ。自然終了時にOffset 0 |

両幅でSegment1のCurrent Tempoは空欄。Core Audio callbackでは120 BPMで、9,216 ticks・6.000秒で自然終了した。48 kHz・16-bitステレオの収録WAVでは、3音が96,000フレーム（2.000秒）間隔。第一音の検出点から第三音の0.500秒後までのPCMは両幅でバイト一致した。狭幅では別途、第三小節のクリック位置から通常のPlayを押すと1.177秒で自然終了することも確認した。[通常幅の再生](../../local/evidence/ui-fidelity/UIF-04-83/main-first-play-playing.jpg) · [狭幅の自然終了](../../local/evidence/ui-fidelity/UIF-04-83/narrow-first-play-ended.jpg) · [WAVとcallbackの独立検査](../../local/evidence/ui-fidelity/UIF-04-83/verification.json)

通常幅ではCommandクリックで第二項目の選択を追加・解除してもOffsetを保持した。第一項目をドラッグすると開始表示が0.250秒から0.750秒へ移り、Undoで元の配置に戻った。狭幅の右クリックは選択を変え、位置線は保持した。素材6ファイルのSHA-256は一致。Release CTest 145件、core ASan／UBSan 144件成功。[ドラッグ直後](../../local/evidence/ui-fidelity/UIF-04-83/main-drag.jpg) · [Undo後](../../local/evidence/ui-fidelity/UIF-04-83/main-undo.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-83/ax.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-83/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-83/ctest-core-asan.log)

選択時の位置線とOffsetを修正して受入。原版の選択画像とのOffset差は、今回の押下位置で10 msと5 ms。Macの折りたたみWave行はラベル付きの矩形、原版は波形を表示する。原版PCMとの比較と音響録音・聴取は未実施。
