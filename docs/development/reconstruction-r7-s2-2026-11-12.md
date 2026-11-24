# R7のS2 Sequence・境界再生・演奏収録

2026-11-12（日本時間）。[R7のRelease候補](../../local/evidence/r7-gui/candidate-integration.sha256)で、音符とExpressionを編集した `Transport Study.pro` の作業コピーを別プロセスで復元した。StageのGrid、CCレーンの展開、60 BPMと8/4が戻った。保存したStageは既存のS2受入ファイルと全バイト一致し、他の子文書12件のSHA-256も維持した。[S2の編集記録](reconstruction-r7-gui-2026-11-12.md) · [原版の再生位置と停止](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md) · [原版のループと境界停止](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md)

| Releaseでの操作 | 保存した演奏と画面の照合 |
| --- | --- |
| Stageを現在位置から再生し、即時停止 | 開始Offsetは10.500秒。0.853秒後に停止し、Offsetは11.353秒、callbackの最終peakは0 |
| Loop Cueを先頭から再生し、1回の折り返し後に次の小節で停止 | Elapsed 3.000秒、Offset 2.000秒、位置3072 ticks。演奏SMFはMIDI 60、61、62、61、62、63の6音と各Note Offを持ち、終端は4608 ticks。WAVの左chで24,000 frames間隔、各6,000 framesの6音を確認した |
| StageでClock Bar Holdを重ね、Ctrlクリックでその枠だけを停止 | Primaryは継続。SMFでPChannel 3のMIDI 77が573〜1257 ticks。先行受入のStage Preserveと先頭720,000 framesを比較し、差は右chの35,840〜78,591 framesだけに現れた。WAVとSMFの対応は丸めを含め半tick以内 |
| Direct／Next BarでLandingへ切替 | Stageの8.000秒にLandingの先頭へ移り、PrimaryはElapsed 16.000秒に自然終了。演奏収録は保持された入れ子の発音も含めて確定した。旧受入のWAVと、手動Secondary区間以外の先頭15秒は一致した |

48 kHzのMac内蔵出力で収録した。最初の重ね再生では停止ボタンの表記を確認し、別名の収録でCtrlクリックの個別停止とTransitionを通した。最終結果には再試行の `R7 Direct` を使った。共有時計・3種類のInvalidation・仮想Core MIDIの境界は既存のS2受入を参照し、最新候補では共有時計を含む範囲WAVを再照合した。物理MIDIと音響録音・聴取は未検証。[S2の既存受入](reconstruction-gui-s2-2026-11-12.md) · [最新候補の独立照合](../../local/evidence/r7-gui/verified-s2.json) · [演奏収録](../../local/evidence/r7-gui/sequence-capture/) · [画面・callbackの時系列](../../local/evidence/r7-gui/sequence-reopened-series.jsonl)
