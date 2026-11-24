# UIF-05-22 Loop and ReleaseのSegment1を先頭から自然終了まで再生する

## 原版の観測

O。DirectMusic Producer 5.3.0.900のLoop and Releaseの再生画像3枚を目視した。120.00 BPM、x100%、OcarinaのC#7の3ノートとDLS Note Offが見える。赤い位置線は最初のノートの途中から、2音目のNote Off後の第3小節へ進む。Elapsed／Offsetは0.805／0.804秒、5.125／5.125秒。自然終了では10.006／0.000秒で、位置線が先頭へ戻る。[原版の操作と時刻](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#同じノートと範囲で保存再生) · [1音目の途中](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-release-audio-playing.jpg) · [2音目の後](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-release-audio-late.jpg) · [自然終了](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-release-audio-ended.jpg)

## macOS Release版との照合

L。UIF-05-21と同じSegment1とProjectに、UIF-05-19で保存したLoop and Release DLPを組み合わせた。ForwardのDLPとの差は0起算の212バイト目の0→1だけ。macOS 15.6.1、Retina 2×の1280／900 ptでそれぞれ別プロセスを起動し、Play From Startを操作した。PChannel名Oboe、Ocarinaの音域、C#7の青い3ノート、Band名DLS Note Offと、0から15,360 ticksまでの5小節を確認した。収録時はExport行を表示した。各画像から読み取った時刻と赤い位置線の座標を比較し、先頭x542と毎秒70 Retina pxの換算値に2 px以内で一致した。操作記録の時刻と画像の時刻は最大43 msずれたため、下表には画像から読み取った時刻を記載した。[1280 ptの1音目の途中](../../local/evidence/ui-fidelity/UIF-05-22/main-early.jpg) · [1280 ptの2音目の後](../../local/evidence/ui-fidelity/UIF-05-22/main-late.jpg) · [900 ptの2音目の後](../../local/evidence/ui-fidelity/UIF-05-22/narrow-late.jpg) · [900 ptの自然終了](../../local/evidence/ui-fidelity/UIF-05-22/narrow-ended.jpg) · [時刻表示の切抜き](../../local/evidence/ui-fidelity/UIF-05-22/elapsed.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-22/ax.json)

| 幅 | 1音目の途中のElapsed／Offset | 2音目のNote Off後のElapsed／Offset | 自然終了のElapsed／Offset |
| --- | --- | --- | --- |
| 1280 pt | 0.757／0.757秒 | 5.088／5.088秒 | 10.000／0.000秒 |
| 900 pt | 0.789／0.789秒 | 5.152／5.152秒 | 10.000／0.000秒 |

D。Core Audio callbackは両幅でDLSの308,003フレームを処理し、監視の取りこぼしは0件。演奏WAVの前後の無音を取り除くと、48 kHz・16-bitステレオの480,000フレームが両幅で一致し、別プロセスの範囲書き出しとも全バイト一致した。試験前後でDLP・SGP・PROは全バイト一致した。現行実装で受入とし、Release CTestは145件成功した。[1280 ptの演奏WAV](../../local/evidence/ui-fidelity/UIF-05-22/outputs/main.wav) · [900 ptの演奏WAV](../../local/evidence/ui-fidelity/UIF-05-22/outputs/narrow.wav) · [範囲書き出し](../../local/evidence/ui-fidelity/UIF-05-22/outputs/offline.wav) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-22/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-22/ctest-release.log)

## ForwardとのPCM比較

D。両条件で同じ48 kHzの合成Ocarinaを使った。ノートの開始0.500／3.500／6.500秒から各Note Offまでを左右チャンネルごとに比較した。1音目は全サンプルが一致し、2・3音目は各チャンネルで最大1 LSBの差だった。各音で1 LSBを初めて超えたフレームは、Note Off後のループ終端の計算値と一致した。計算にはループの終端52,374フレームと1周23,176フレーム、Note Offまでの折返し0／1／2回を使った。[Forwardの範囲書き出し](../../local/evidence/ui-fidelity/UIF-05-21/outputs/offline.wav) · [比較コード](../../local/evidence/ui-fidelity/UIF-05-22/verify.py)

| Note Off | 1 LSBを超えた時刻（先頭から） | その後50 msの最大差 |
| --- | --- | --- |
| 0.875秒 | 1.591125秒 | 346 LSB |
| 5.000秒 | 5.073958秒 | 805 LSB |
| 8.250秒 | 8.556792秒 | 638 LSB |

原版の44,601 HzのOcarina PCMと元録音は手元にないため、照合はMacの合成PCMでのループ境界と画面に限る。実音の録音・聴取は未実施。次は資料の3周波数を使う試験PCMを作り、両方式のDLPとProject、3ノートの初期表示を照合する。
