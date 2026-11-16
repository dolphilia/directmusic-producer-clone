# SEG-14 DLS Region の短いノートと Volume Release

2026-11-16。DirectMusic Producer 5.3.0.900 の調査用コピーで、FarmGame の **Ocarina** を使った。Region の **Forward** と **Loop and Release** の各方式で Volume Release を4段階に変え、同じ5つのノートを再生した。スクリーンショット16枚、WAV 8本。Release **2.400 秒と 3.600 秒**の Loop and Release で、**0.125 秒のノート**でも終端区間に対応する約1,134 Hzが検出された。 [Region の設定・保存と試験 PCM の前回調査](seg-14-dls-note-release.md)

## Instrument Editor と比較入力

1. Project Tree の **FarmGame.dlp** をダブルクリックし、**FarmGame > Instruments > Ocarina** を開く。Instrument Editor に鍵盤と Region が出る。DLS1 の黄色い行に OCARINA の灰色の帯があり、Region の鍵域を示す。Wave と Root の欄は **Ocarina**、**C#7**。
2. 右端のスクロールバーを下げると **Instrument Articulation** の **Volume** が見える。表示は秒。Attack には赤、Decay には緑、Release には青が使われ、右のグラフにも青い減衰区間がある。Release 欄で **00.600** と **03.600** の両端を読み取った。3.600 秒の図で Release の右に表示される 03.601 は別の欄。
3. 8件の入力は、前回原版で保存した2方式の試験 DLP を基に作った。Region のループ方式は先頭から186バイト目（0起点）の **0** と **1**。各方式の Release は Instrument Articulation の **EG1 Release Time**（宛先 0x0209）を保存する4バイト（278–281）だけを調整した。1.200 秒の入力は前回の保存値（約1.199522 秒）を使用した。Wave の既定値は全件 **Forward**。画面では両端の Release 値を読み取り、各録音は DLP の Region の値と照合した。 [生成条件とハッシュ](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/fixture.json) · [入力生成コード](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/prepare_release_matrix.py)

![Project Tree の FarmGame.dlp を展開し、Instruments に Ocarina を表示](figures/dls-short-collection.jpg)
![Ocarina の Instrument Editor。鍵盤、黄色い行の Region 帯と Root C#7](figures/dls-short-instrument.jpg)
![F06 の Volume。Release は 00.600 秒](figures/dls-short-release-06.jpg)
![R36 の Volume。Release は 03.600 秒、右側の時間欄は 03.601](figures/dls-short-release-36.jpg)

## Segment エディターと再生

**Segment1** は 120.00 BPM、4/4、11小節、22秒。Sequence のトラック見出しは **1: 1 (Oboe)**、展開した Part と鍵盤の表示には **Ocarina** が出た。ピアノロールに MIDI 85（C#7）を5つ置き、Velocity は全て100、演奏先は Band の PChannel 1。録音時は **x100%** で **Play From Start** をクリックし、自然終了まで待った。 [全条件共通の Segment1.sgp](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/inputs/Segment1.sgp)

| ノート | 開始 Tick | 長さ Tick | 開始（秒） | 長さ（秒） | Note Off 相当（秒） |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 768 | 192 | 0.500 | 0.125 | 0.625 |
| 2 | 6,912 | 576 | 4.500 | 0.375 | 4.875 |
| 3 | 13,056 | 960 | 8.500 | 0.625 | 9.125 |
| 4 | 19,200 | 1,344 | 12.500 | 0.875 | 13.375 |
| 5 | 25,344 | 2,304 | 16.500 | 1.500 | 18.000 |

Note Off 相当位置はファイル内の開始＋長さから算出した。画面の位置線と Elapsed は撮影時の表示で、終端成分の検出は録音で行った。再生中は停止アイコンと位置線が現れ、自然終了すると緑の再生アイコンと Offset 0 に戻る。縦スクロール位置によって C#7 が画面外になる試行もあった。全8件の Project で共通の SGP をハッシュ照合し、録音からも各回5音を検出した。青い光と黒い大きな矢印は操作ツールの表示。 [全条件の入出力照合](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/audit.json)

![第1・3・5・7・9小節に長さの異なる5つの C#7。再生前、120.00、x100%](figures/dls-short-segment-ready.jpg)
![F06 の最短音の Note Off 後。Elapsed 0.864 秒](figures/dls-short-f06-during-first.jpg)
![R06 の最短音の上に位置線がある。Elapsed 0.567 秒](figures/dls-short-r06-during-first.jpg)
![F24 の第1小節後半。Elapsed 1.553 秒](figures/dls-short-f24-near-loop-end.jpg)
![R24 の第1小節後半。Elapsed 1.556 秒](figures/dls-short-r24-near-loop-end.jpg)
![R36 の第1小節後半。Elapsed 1.534 秒](figures/dls-short-r36-near-loop-end.jpg)
![R36 の第10小節の先頭付近。Elapsed 18.128 秒、Offset 18.174 秒](figures/dls-short-r36-after-last-note.jpg)
![F06 の自然終了。Elapsed 22.010 秒、Offset 0](figures/dls-short-f06-finished.jpg)
![R36 の自然終了。Elapsed 22.003 秒、Offset 0](figures/dls-short-r36-finished.jpg)
![F36 の自然終了。表示された鍵域が低く、C#7 の青いノートは表示範囲外](figures/dls-short-f36-viewport.jpg)

## ループ区間と終端区間の検出

前回と同じ **44,601 Hz、16-bit、Mono** の試験 PCM を使用した。Region の Root は85、ループ開始は29,198、長さは23,176サンプル。各範囲の右端は含まない。

| PCM の区間 | サンプル範囲 | 周波数 | C#7 での単純換算 |
| --- | --- | ---: | ---: |
| 冒頭 | 0–29,198 | 432.293 Hz | 発音後 0〜0.65465 秒 |
| ループ | 29,198–52,374 | 687.028 Hz | 1周目 0.65465〜1.17428 秒 |
| 終端 | 52,374–81,438 | 1,134.054 Hz | 約0.65164 秒分 |

先頭4音の Note Off 相当位置より後に来る最初のループ終端は、いずれも発音から **1.17428 秒**。最後の1.500秒のノートでは次周の **1.69391 秒**。これらはサンプル位置からの計算値。

下表は Loop and Release で終端成分が検出基準を初めて満たした時刻。単位は発音開始からの秒。**—** は基準を満たした連続区間がなかった条件。

| Volume Release | 0.125秒の音 | 0.375秒の音 | 0.625秒の音 | 0.875秒の音 | 1.500秒の音 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0.600秒 | — | — | — | — | — |
| 1.200秒 | — | — | — | 1.300 | — |
| 2.400秒 | 1.310 | 1.310 | 1.310 | 1.350 | 1.875 |
| 3.600秒 | 1.305 | 1.305 | 1.305 | 1.310 | 1.830 |

同じ区間で**ループの687 Hz**を検出した最初の時刻は、0.600秒の Release・長さ0.625秒で **0.695秒**。1.200秒の Release・最短0.125秒では **0.690秒**、2.400秒と3.600秒では各5音とも **0.655秒**。短いノートがループ区間に入る手前で Note Off 相当位置を過ぎた後も、録音にループ区間の成分が現れた。

比較のため、計算したループ終端から **10〜120 ms 後**の1,134 Hzの最大振幅を記録した。各セルは **Forward ／ Loop and Release** の順。

| Volume Release | 0.125秒の音 | 0.375秒の音 | 0.625秒の音 | 0.875秒の音 | 1.500秒の音 |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0.600秒 | 0.000004 ／ 0.000003 | 0.000006 ／ 0.000004 | 0.000009 ／ 0.000010 | 0.000054 ／ 0.000306 | 0.000172 ／ 0.002981 |
| 1.200秒 | 0.000008 ／ 0.000005 | 0.000004 ／ 0.000006 | 0.000013 ／ 0.000678 | 0.000071 ／ 0.007653 | 0.000287 ／ 0.020313 |
| 2.400秒 | 0.000008 ／ 0.000967 | 0.000030 ／ 0.003406 | 0.000089 ／ 0.011041 | 0.000304 ／ 0.035321 | 0.000690 ／ 0.057696 |
| 3.600秒 | 0.000014 ／ 0.005925 | 0.000086 ／ 0.012938 | 0.000231 ／ 0.028192 | 0.000372 ／ 0.059724 | 0.000562 ／ 0.084403 |

0.600秒と1.200秒でも、1.500秒のノートでは同時刻の Forward より大きな 1,134 Hz 成分が出た。687 Hzなどの成分も残り、この試行の連続判定には届かなかった。前回の1.200秒・1.500秒の録音は別の判定方法で終端成分を確認している。今回の検出時刻は、出力で成分が分離して基準を満たした時刻を示す。内部でのサンプル位置の切替や、終端の最後のサンプルを再生したかは測定範囲外。 [前回の録音と判定](seg-14-dls-note-release.md) · [窓ごとの測定値](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/audio-measurements.json)

## 録音と判定条件

録音は既定の Windows 出力のループバック、48 kHz・32-bit float・ステレオ、各30秒。開始時の不連続は全件で最初の発音より前、タイムスタンプエラーは0件。物理スピーカー側の出力は未確認。左右平均に対し、各発音は2 ms RMS が0.015を超えた最初の区間に揃えた。その後は20 msの Hann 窓を5 msずつ進め、3周波数の振幅を計算した。687 Hz の検出には他の2周波数の最大の3倍超かつ0.0002以上が4窓連続することを用いた。1,134 Hz は、計算上のループ終端の40 ms前から終端 PCM 長の分だけ後までを調べ、他の2周波数の最大の3倍超かつ0.0006以上、同時刻の Forward の8倍以上を4窓連続で満たすことを基準にした。時刻は最初の該当窓の中心。 [測定コード](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/measure_release_matrix.py) · [全ファイルの照合コード](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/audit_release_matrix.py)

| Volume Release（秒） | Forward | Loop and Release |
| ---: | --- | --- |
| 0.600 | [F06](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/F06/output.wav) | [R06](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/R06/output.wav) |
| 1.200 | [F12](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/F12/output.wav) | [R12](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/R12/output.wav) |
| 2.400 | [F24](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/F24/output.wav) | [R24](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/R24/output.wav) |
| 3.600 | [F36](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/F36/output.wav) | [R36](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/R36/output.wav) |

試験素材と全8件の Project の DLP・SGP は再生前後でハッシュが一致した。調査用コピーを閉じ、開始時に使用していたコピーを1件だけ起動した。Project を閉じ、**x50%**、View は **Project Tree、Standard Toolbar、Status Bar、Transport Controls** の4項目。 [画像の出典、寸法とハッシュ](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/published-figures.json) · [復元後のプロセス記録](../../../work/original-gui/SEG-14-dls-short-note-release/20261115T235305101Z/captures/99-original-processes.json)

![View のチェックは Project Tree、Standard Toolbar、Status Bar、Transport Controls](figures/dls-short-view.jpg)
![元の原版コピーを最大化。Project を閉じ、Alternate Tempo x50%](figures/dls-short-idle.jpg)
