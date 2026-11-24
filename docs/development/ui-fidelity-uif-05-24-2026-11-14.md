# UIF-05-24 3周波数の試験Projectを両方式で自然終了まで再生する

## 原版の観測

O。DirectMusic Producer 5.3.0.900のForwardとLoop and Releaseの画像を2枚ずつ目視した。120.00 BPM、x100%、OcarinaのC#7の3ノートの表示中、Forwardの赤い位置線は第4小節の3音目の手前、Loop and Releaseは第3小節の2音目の後にある。Elapsed／Offsetは6.369／6.368秒と5.830／5.828秒。自然終了ではそれぞれ10.012／0.000秒と10.006／0.000秒で、位置線は譜面の先頭へ戻る。調査本文は、Loop and Releaseの長い2音でのみループ後の1,134 Hzを検出し、短い音は閾値未満だったと報告している。[原版の測定](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#note-off-後に出る-pcm-の区間) · [Forward再生中](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-probe-forward-middle.jpg) · [Forward終了](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-probe-forward-ended.jpg) · [Loop and Release再生中](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-probe-release-middle.jpg) · [Loop and Release終了](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-probe-release-ended.jpg)

## macOS Release版の画面と演奏収録

L。UIF-05-23と同じ44,601 Hzの試験PCM、DLP、SGP、PROを1280／900 ptでそれぞれ別プロセスで開いた。Export行で演奏収録を開始し、Play From Startを押した。両方式・両幅で、Ocarinaの3ノートとDLS Note Offの表示を保ち、赤い位置線が原版と同じ小節・ノート間へ進んだ。画像のElapsed／OffsetはForwardで6.229／6.229秒と6.240／6.240秒、Loop and Releaseで5.685／5.685秒と5.675／5.675秒。いずれも停止操作なしで10.000秒（15,360 ticks）で終了し、Offset 0.000秒と先頭の位置線に戻った。位置線は画像の表示時刻からの計算値に2 Retina px以内で一致した。[Forwardの比較用画像](../../local/evidence/ui-fidelity/UIF-05-24/mac-forward.jpg) · [Loop and Releaseの比較用画像](../../local/evidence/ui-fidelity/UIF-05-24/mac-release.jpg) · [時刻表示](../../local/evidence/ui-fidelity/UIF-05-24/mac-times.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-24/ax.json)

L。Core Audioの演奏WAVを48 kHz・16-bitステレオで収録した。いずれも先頭の無音を除いた10秒間の480,000フレームが、各方式の範囲書き出しと全バイト一致した。範囲終了後の収録ではForwardに最大1 LSBの残りがあり、Loop and Releaseは無音だった。監視の取りこぼしは4回とも0件で、DLS処理はForwardで346,797フレーム、Loop and Releaseで325,715フレームだった。入力3ファイルは試験前後で全バイト一致した。Release CTestは145件成功。[Forwardの演奏WAV](../../local/evidence/ui-fidelity/UIF-05-24/outputs/forward-main.wav) · [Loop and Releaseの演奏WAV](../../local/evidence/ui-fidelity/UIF-05-24/outputs/release-main.wav) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-24/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-24/ctest-release.log)

## ループ後に現れる成分と減衰の差

L。左右の平均をフルスケール1に換算し、20 msのHann窓を5 ms間隔で測った。両方式で、各音の冒頭では432 Hz、Note Offを経てループ終端の60 ms前では687 Hzが優勢だった。Loop and Releaseでは1,134 Hzが0.0006と同時刻のForwardの8倍を超える窓が4回連続した最初の位置を検出時刻とした。時刻の基準は楽譜のNote Onと、原版資料が使った2 ms窓のRMS 0.015超過の両方で照合し、この収録では一致した。ループ終端は44,601 Hzと折返し0／1／2回から計算した。[測定コード](../../local/evidence/ui-fidelity/UIF-05-24/verify.py) · [各窓の3周波数](../../local/evidence/ui-fidelity/UIF-05-24/spectrum-windows.json)

| 音の長さ | ループ終端（発音から） | 原版の検出 | Macの検出 | 終端から10〜120 msのMacの最大振幅 Forward／Loop and Release |
| --- | --- | --- | --- | --- |
| 0.375秒 | 1.174279秒 | 閾値未満 | 1.170秒 | 0.00000187／0.010277 |
| 1.500秒 | 1.693908秒 | 1.690秒 | 1.690秒 | 0.00000330／0.026198 |
| 1.750秒 | 2.213538秒 | 2.215秒 | 2.210秒 | 0.00000259／0.019108 |

L・D・I。原版の収録は32-bit floatで、Macは16-bit。原版の入力振幅と元録音は手元にない。そこで同一入力内の3音目と2音目の振幅比を比べた。Loop and Releaseで原版は0.0805、Macは0.7294。現行Macの音量Releaseは振幅を直線的に落とす。DLS Level 1.1bの静的なReleaseをフルスケールから−96 dBまでの一定dB傾斜として計算すると、1.200秒設定で両音のNote Offからループ終端までの時間差0.270秒に対する振幅比は0.0835になる。短い音と2音目の予測比も0.0038まで下がる。これらはRelease曲線が差の有力な説明になる。原版の曲線そのものの直接測定と、実音の録音・聴取は未実施。[現行のRenderer](../../modules/engine/src/renderer.cpp#L477) · [Downloadable Sounds Level 1.1b、pp.11–13](https://citeseerx.ist.psu.edu/document?doi=544167bbd9658afa41ee684d91ec9827f598d071&repid=rep1&type=pdf)

再生位置・自然終了と、ループ終端で成分が切り替わる時刻を受入。短い音の閾値判定と長い2音の相対減衰は保留。次はDLSの静的なEG1 Releaseを見直し、同じ試験素材と既存の再生・途中シークで差を再検証する。
