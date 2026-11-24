# UIF-04-62 Synth Statusの浮動とReset

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `meter-86-synth-floated.jpg` | 726×60 pxの浮動枠。左からCPU、Voices、Memory Use、Latency、Reset。Voicesは0、Peakは13、時刻は13.310秒。 |
| `meter-87-synth-reset-floating.jpg` | 浮動中にResetを押すとVoicesのPeakと時刻が0に戻る。Memory Useは3166Kのまま、Latencyは117 msから123 msへ変化している。 |
| `meter-88-synth-redocked.jpg` | Transport直下へ戻ったSynth StatusはVoices 0、Peak 0。停止中のSSBirdでElapsed 3.608秒、Offset 0。Timelineの上端は浮動中のy=105付近からy=135付近へ戻る。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#ドッキングと浮動時の操作) · [原版の浮動枠](../../legacy/windows/docs/analysis/original-gui/figures/meter-86-synth-floated.jpg) · [原版のReset](../../legacy/windows/docs/analysis/original-gui/figures/meter-87-synth-reset-floating.jpg) · [原版の再ドッキング](../../legacy/windows/docs/analysis/original-gui/figures/meter-88-synth-redocked.jpg)

L。macOS 15.6.1、Retina 2×のRelease。1280×828 ptと別プロセスの900×828 ptで照合した。UIF-04-53の合成Projectから、2声の後に11声を重ねるNightと、単音のBirdを生成した。変更前はResetの右側をドラッグしても本体に留まった。Reset外側に4 ptのドラッグ領域を設け、既存の4つの表示欄とResetを、Output Statusと共通の浮動枠へ移すようにした。タイトルのダブルクリックまたはEscapeで再ドッキングする。赤い閉じるボタンで隠した後、同じ起動中はViewから同じ位置に再表示できる。浮動位置の別起動への保存は今回の対象外とした。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-62/fixture.cpp) · [変更前のドラッグ後](../../local/evidence/ui-fidelity/UIF-04-62/before-drag.jpg)

両幅で浮動枠は726×60 pt（1452×120 px）。本体の作業領域上端は114→84→114 ptと移動した。浮動中にVoicesが2→13へ更新され、Nightの自然終了と余韻の後は0声・Peak 13・ピーク時刻2.581秒を保持した。Reset直後にVoicesのPeakと時刻が0へ戻り、CPUの最初の診断値はResetから0.075秒だった。48 kHzのCore Audio callbackでDLSの出力と13声を照合した。Memory Useは18.8 KiB、Latencyは28.0 ms。音源・機器に依存する数値、単位表記、文字の太さには原版との差がある。[原版とMacの表示比較](../../local/evidence/ui-fidelity/UIF-04-62/comparison.png) · [900 ptでの浮動中の13声](../../local/evidence/ui-fidelity/UIF-04-62/narrow-live.jpg) · [900 ptでのReset](../../local/evidence/ui-fidelity/UIF-04-62/narrow-reset.jpg)

再ドッキング後もNightのElapsed 9.600秒、表示上のOffset 0と、Reset後のVoicesを保持した。通常幅でBirdを別に再生すると3.600秒で自然終了した。共通の浮動枠へ移したOutput Statusも、11〜23の13枠を保持して浮動・再ドッキングできた。900 ptでは閉じるボタン、Viewからの再表示、Escapeによる復帰も確認した。[Nightの再ドッキング](../../local/evidence/ui-fidelity/UIF-04-62/main-redocked.jpg) · [Birdの停止画面](../../local/evidence/ui-fidelity/UIF-04-62/main-bird.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-62/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-62/verification.txt)

PRO、SGP 2本、DLPは照合前後で全バイト一致。Release CTest 145件成功。実音の録音・聴取と物理MIDIは今回未検証。浮動、数値更新、Reset、再ドッキングを修正して受入。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-62/ctest-release.log)
