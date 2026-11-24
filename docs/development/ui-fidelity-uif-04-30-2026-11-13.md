# UIF-04-30 Transition後にStop Immediately

O。SEG-10の図28を目視した。Stop Immediate後は緑の再生ボタンに戻り、Transportの選択はC-Pickup、最大化した子窓はA-Primary、Aの位置線は第4小節線。表示はElapsed 6.006秒、Offset 5.999秒。図28は停止後までの記録で、同じ選択からの再開はMacで追加確認した。[原版の停止後](../../legacy/windows/docs/analysis/original-gui/figures/seg-transition-pickup-28-stop.jpg) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-30/original.sha256)

L。UIF-04-29と同じReleaseとProjectを使用。1280 pt、900 pt、別起動でBarline／After Prepare Timeを明示し、AからCへ第4小節頭で切り替えた。CのMIDI 60が鳴っている間に、Transport左側のStop Immediatelyをクリックした。両方の停止ボタンが再生表示に戻り、Cの論理ノードとTransportの選択、最大化したAの子窓、Aの第4小節線の位置を保持した。3試行のPROと両SGPは入力とバイト一致した。[停止画面の比較](../../local/evidence/ui-fidelity/UIF-04-30/stop-comparison.png) · [ボタンの状態変化](../../local/evidence/ui-fidelity/UIF-04-30/transport-strip.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-30/accessibility.json)

| 試行 | 停止時のElapsed | Cの停止tick | 停止後の無音から再開まで |
| --- | ---: | ---: | ---: |
| 1280 pt | 6.549秒 | 844 | 11.825秒 |
| 900 pt | 6.539秒 | 827 | 1.382秒 |
| 別起動 | 6.528秒 | 811 | 1.393秒 |

Macの停止時刻はC本体のMIDI 60の開始から28〜49 ms後。通常幅の演奏SMFではMIDI 60のNote Onは9984 ticks、停止によるNote Offは10060 ticks。各WAVで停止位置から約15 msの減衰後に無音となり、停止中のcallbackでピークと発音数は0になった。通常幅では再開前に2本目の演奏SMFを指定したため、無音区間が長い。Aの位置線は3試行とも9216 ticks。MacのOffsetは再生対象のCを基準に0.528〜0.549秒を示し、図28のOffsetとは基準が異なる。[通常幅のWAV](../../local/evidence/ui-fidelity/UIF-04-30/main.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-04-30/narrow.wav) · [別起動のWAV](../../local/evidence/ui-fidelity/UIF-04-30/reopen.wav) · [停止までの演奏SMF](../../local/evidence/ui-fidelity/UIF-04-30/main.mid)

同じボタンでPlay From Startを実行すると、Cを選択したまま次の再生回に入り、Cの保存設定に沿ってMIDI 67・73と本体のMIDI 60が鳴った。Aの子窓は表示されたままで、前回の位置線は消えた。3本のWAVでCの3音を確認し、通常幅の演奏SMFではPPQ 768でNote Onが0、768、1728 ticks、AのMIDI 50は0件だった。再開後の即時停止でも緑の再生表示と無音に戻った。[再開時の画面](../../local/evidence/ui-fidelity/UIF-04-30/main-restarted.jpg) · [再開の演奏SMF](../../local/evidence/ui-fidelity/UIF-04-30/main-restart.mid) · [画素・音声・保存値の独立検査](../../local/evidence/ui-fidelity/UIF-04-30/verification.json)

図28の停止操作とMacでの先頭再生は現行Releaseで受入。Release CTest 145件成功。実音の録音・聴取と物理MIDIは未検証。次は図29・30の初回の異常終了と再起動後の復旧を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-30/ctest-release.log) · [検証したReleaseとZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-30/release.sha256)
