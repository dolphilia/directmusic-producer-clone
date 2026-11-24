# UIF-04-51 Synth Statusを表示した状態での文書切替と再起動

| 原版画像（O、1280×752 px） | 目視した状態 |
| --- | --- |
| `meter-04-synth-empty.jpg` | FarmGameProjectが展開され、子窓は空。Transport Controls直下にCPU、Voices、Memory Use、Latency、Reset。Voicesは0／Peak 0。 |
| `meter-05-open-bird.jpg` | SSBirdを開く操作の直後。Synth Statusが見える一方でProject Treeが空白。 |
| `meter-07-after-crash-relaunch.jpg` | 同じ実行ファイルを起動し直した直後。Project未オープン、Synth Statusなし。 |
| `meter-12-bird-stable.jpg` | 標準4項目でProjectを開き、SSBirdを表示。PrimaryにSSBird、Treeに他の文書、Timelineに100 BPMとPChannel 11が見える。 |

本文には、SSBirdを最初に開いた後に原版プロセスが終了した1回の観測がある。Windowsのイベント1000に `SegmentDesigner.ocx`、例外 `0xc0000005`、オフセット `0x0002b8b3` が記録された。別起動後は標準表示で先にSSBirdとBGNightを開き、Synth Statusを表示して両方を再生できた。Synth Statusと原版の異常終了の因果関係は未確定。[原版の起動と復帰](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#調査開始時の終了と復帰)

L。macOS 15.6.1、Retina 2×のRelease、1280×828 ptと900×828 pt。短いBird（100 BPM、PChannel 11、1声）とNight（120 BPM、PChannel 11〜13、最大3声）の合成Projectを使った。両文書は同じDLSのサイン波を参照する。原版のPattern／Style素材との音色や発音数の一致はこの素材では測れない。[合成Projectの生成元](../../local/evidence/ui-fidelity/UIF-04-51/fixture.cpp)

変更前から、Synth Statusを表示した状態で両文書を開けた。変更前の数値は枠のない文字列で、30 ptの行は約765 pt幅だった。4つの値を22 pt高の枠付き1行表示にし、11 ptの文字を中央へ配置した。Resetは40 pt幅、行全体は約720 pt幅で、原版の約724 pxに近い。行の高さは30 ptのままで、隠すとTreeと作業領域が同じ高さだけ戻る。表示値は引き続きMacの実測値。フォント、数値の桁・単位、計測対象は差として残る。[原版、変更前、変更後のツールバー](../../local/evidence/ui-fidelity/UIF-04-51/toolbar-comparison.jpg)

標準4項目で別起動し、BirdとNightを開いてからSynth Statusを追加した。900 ptでは先にSynth Statusを追加してからTreeでBirdとNightを開き、Windowの矢印とEnterでBirdへ切り替えた。どちらの順でもTreeに両文書が残り、PrimaryとTimelineが選んだ文書に追従した。通常終了後は最後のProjectがTreeに復元され、文書はTreeから開く。Synth Statusの表示を有効にした状態も別起動で保持された。Macでは原版の異常終了は再現しなかった。[標準表示のView](../../local/evidence/ui-fidelity/UIF-04-51/final-standard-view.jpg) · [標準表示で開いたBird](../../local/evidence/ui-fidelity/UIF-04-51/final-bird-standard.jpg) · [狭幅で文書を開く前](../../local/evidence/ui-fidelity/UIF-04-51/narrow-synth-expanded.jpg) · [狭幅のWindow](../../local/evidence/ui-fidelity/UIF-04-51/narrow-window-menu.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-51/ax.json)

再生中のCore Audio callbackは48 kHz。通常幅でNightが最大3声で3.000秒、Birdが1声で3.600秒、狭幅で切替後のBirdが1声で3.600秒に自然終了した。両文書の発音とPCM集計19,200 bytesを確認。PRO、SGP 2本、DLPは全バイト一致。Release CTestは145件成功。UIF-04-51は修正して受入。原版の一度の異常終了は既存記録に基づく。実音の録音・聴取は未実施。次はSynth Statusの再生中と停止後の表示値を照合する。[独立検査](../../local/evidence/ui-fidelity/UIF-04-51/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-51/ctest-release.log)
