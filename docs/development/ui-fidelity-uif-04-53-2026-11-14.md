# UIF-04-53 Synth Statusの即時停止・余韻・Reset

| 原版画像（O、1280×752 px） | 目視した状態 |
| --- | --- |
| `meter-25-night-stopped.jpg` | Transportは緑の開始表示へ戻り、Elapsedは4.127秒。Voices 6、Peak 6、ピーク時刻2.575秒。 |
| `meter-26-night-tail-ended.jpg` | 約0.65秒後、停止位置は同じ。Voicesは3へ減り、Peak 6と2.575秒を保持。 |
| `meter-27-synth-reset-after.jpg` | Voices 0、Peak 0、時刻0。CPU Peakは0.4%から0.1%へ変わり、時刻は0。Memory Useは3166Kのまま。 |
| `meter-30-synth-hidden.jpg` | Synth Statusを隠すとTimelineとTreeが30 px上へ戻り、停止位置とElapsedは保持。 |

原版の観測は画面の声数と時刻。停止後の信号、リリースの設定値、音源内部の計数方法はこの記録にない。[原版の停止とReset](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#synth-status-の表示と値) · [原版4枚の操作部](../../local/evidence/ui-fidelity/UIF-04-53/original-toolbar.jpg)

L。macOS 15.6.1、Retina 2×のRelease、1280×828 ptと900×828 pt。UIF-04-52の合成Nightを延ばし、同じPCMを参照するDLS楽器を2つ用意した。先に2声、後から4声を重ね、3声のEG1 Releaseを0.20秒、残り3声を1.70秒に設定した。Standard StereoとStandard Stereo & Reverbで同じ素材を再生した。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-53/fixture.cpp)

変更前のResetはピーク値を次のcallbackから計り直したが、CPUピーク時刻はデバイス起動基準のままだった。Resetを受け取ったcallbackをCPUピーク時刻の新しい起点にした。最初のブロックは0秒で、その後のCPU負荷が上回るたびにResetからの時刻へ更新する。停止中で声数が0なら、Voicesのピークと時刻も0になる。計測を続けながら画面を取得するため、変更後の静止画のCPUピーク時刻は0.267秒だった。[変更前のReset](../../local/evidence/ui-fidelity/UIF-04-53/before-reset.jpg) · [変更後のReset](../../local/evidence/ui-fidelity/UIF-04-53/main-reset.jpg)

両幅のStandard Stereoで即時停止後にTransportが止まり、48 kHz・512 framesのCore Audio callbackは余韻中に6声、3声、0声を観測した。画面でも停止後の3声と、余韻が消えた0声を確認した。ピークは6声・2.581秒を保持し、0声で出力ピークは0になった。停止時のElapsedは通常幅4.267秒、狭幅4.107秒で、その後はどちらも停止位置を保持した。Reset直後に診断が初めて拾ったCPUピーク時刻は0.043秒と0.064秒。Memory Useは18.8 KiB、Latencyは28.0 msで、Viewで行を隠すとTreeとTimelineが30 pt上へ戻った。通常幅で再表示しても停止位置とReset後のVoicesを保持した。[停止と表示の比較](../../local/evidence/ui-fidelity/UIF-04-53/macos-toolbar.jpg) · [狭幅の操作記録](../../local/evidence/ui-fidelity/UIF-04-53/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-53/verification.txt)

Standard Stereo & Reverbの即時停止では、Macの既存のAudioPath停止処理により、停止後のcallbackは0声・無音だった。ピーク6と時刻は保持した。経路による違いを残差として記録し、原版の停止時の音声と同じ条件での比較は保留する。入力のPRO、SGP 2本、DLPは全バイト一致。Release CTestは145件成功。UIF-04-53の表示、ピーク保持、Reset、表示解除は修正して受入。実音の録音・聴取は未実施。[残響あり経路の停止画面](../../local/evidence/ui-fidelity/UIF-04-53/routed-stop.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-53/ctest-release.log)
