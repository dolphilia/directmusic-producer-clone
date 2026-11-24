# R7のS3 Band・DLS試聴・Wave配置

後続のR7候補では、条件付きDLSの通常再生と範囲WAVを修正し、このS3のDLS成分とWave配置を再照合した。[条件評価の追加検証](reconstruction-r7-dls-transport-2026-11-12.md)

2026-11-12（日本時間）。S1・S2と同じMac Release候補で、`S3 Study.pro` の合成素材を作業コピーにして編集した。Band0の入口は原版の操作撮影、Wave項目の時刻と固定方法は同梱Helpを参照した。DLS Conditionsの試聴先選択はMacで決めた設定を用いた。[候補のSHA-256](../../local/evidence/r7-gui/candidate-integration.sha256) · [原版のBand](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md) · [Wave項目のHelp](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track.md) · [DLS Conditionsの前回検証](reconstruction-gui-dls-conditions-2026-11-12.md)

| 操作 | 照合した結果 |
| --- | --- |
| SequenceからBand0を開き、DLS割当の選択を取り消してから確定 | PChannel 1がCollectionのGUIDを参照し、Volumeを127から100へ変更した。Pan 64を保持した |
| DLSのRegion 1でVelocity下限を80に変更し、キー60・Velocity 96を試聴 | 試聴先を切り替えるとRegion 1の330.0049 HzとRegion 2の550.0143 Hzを確認した。条件が偽のRegion 1、解決不能のRegion 3はそれぞれ無音。保存済みの3条件式とPCMプールは入力と一致した |
| Wave文書の800 samplesを50%へ縮小し、TimelineのWave項目を編集 | Lengthを固定し、Clock Timeで開始0.7500123秒、終了0.8500123秒。Performanceの減衰を−9 dB、Loopを80〜229 samples、Variationsを1・2にした。Wave参照GUIDと元の取込WAVを保持した |
| 設定だけを渡して別プロセスでProjectを復元し、再演奏 | 試聴先の `44.1 kHz QA` とWave項目の時刻・参照を復元した。実際のCore Audio出力は48 kHz／256 frames。DLS 15,719 frames、Wave 4,800 framesを生成し、2秒で自然終了した。無変更保存後も素材・文書5件のSHA-256が一致した |

別起動した同じ候補で48 kHzの範囲WAVを書き出した。Waveの区間は36,001〜40,800 frames。保存PCM、ループ、減衰とBand設定から独立に計算した両chの4,800 framesとint16で一致した。DLS Conditionsの照合範囲は試聴。通常のTransportと範囲書き出しには条件評価の接続が残る。音響録音・聴取はR0-04で扱う。[別起動の画面](../../local/evidence/r7-gui/s3-restored.png) · [Core Audio診断](../../local/evidence/r7-gui/s3-reopened.json) · [独立照合](../../local/evidence/r7-gui/verified-s3.json) · [照合スクリプト](../../local/evidence/r7-gui/verify-s3.py)
