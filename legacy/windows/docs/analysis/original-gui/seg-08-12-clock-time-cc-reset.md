# SEG-08・12 Clock Time ループと Pitch Bend・Expression の Reset

2026-11-16。DirectMusic Producer 5.3.0.900 の無改変コピーで、Repeat 2 の Clock Time ループを調べた。開始 **2000 ms**、終点 **6000 ms** では、**5999 ms** に置いた中立値が次の周に反映された。**6000 ms** に置いた中立値は、最終周で終点を越えた後の C5 に反映された。UI と保存値、29枚の画面、15本の録音を照合した。 [音楽時刻の前回調査](seg-08-cc-loop-reset.md) · [Loop タブの原版ヘルプ](../../../work/original-gui/SEG-11-12/20261111T034632165034Z/help/looptab.htm)

## ループの単位と Segment の長さ

1. **Segment1** を選んで F11 を押し、**Segment Properties > Loop** を開く。初期状態は **Repeat 2**、Music Time の Loop Start **2・1・1・0**、Loop End **4・1・1・0**。**Clock Time Looping (Mils)** をオンにすると Start と End が有効になり、Music Time の値は残ったまま灰色になる。
2. End に **6000**、Start に **2000** を入力し、フォーカスを移して確定した。保存した SGP の `segh` はフラグ **2**、時刻 **20,000,000〜60,000,000**（100 ns単位）。Music Time の端点は **3072〜9216** を保持した。
3. **Segment** タブの **Length** を開くと、初期状態は **Number Measures 4** と **0:08:000**。**Clocktime** を選んで **0分8秒0 ms** を確定すると、Length ボタンの表示は **0:08:000** になった。ループの時刻はそのまま。保存ではフラグ **3**、参照時刻の長さ **80,000,000**。終了6001 msにした派生素材を開き直して、Loop の **2000〜6001** と Length の **0:08:000** を確認した。 [原版で保存したループ](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/saved/UI-clock-6000.sgp) · [長さも Clocktime で保存](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/saved/UI-clock-length-6000.sgp) · [6001 ms の試験 SGP](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/inputs/X-Late/Project2/Segment1.sgp)

![初期の Segment Properties。長さは 4 Bars](figures/seg-cc-clock-segment-music.jpg)
![Music Time の Loop タブ。Repeat 2、始点は第2小節、終点は第4小節](figures/seg-cc-clock-loop-music.jpg)
![Clock Time Looping をオン。0の時刻欄が有効になり、Music Time が灰色](figures/seg-cc-clock-loop-enabled.jpg)
![Start 2000、End 6000 ms を確定した Loop タブ](figures/seg-cc-clock-loop-6000.jpg)
![Segment Length の Number Measures。4小節と 0:08:000](figures/seg-cc-clock-length-bars.jpg)
![Clocktime を選択。0分8秒0 ms を表示](figures/seg-cc-clock-length-clock.jpg)
![開き直した素材の Length は 0:08:000](figures/seg-cc-clock-length-readback.jpg)
![開き直した 1 ms 延長条件。Start 2000、End 6001](figures/seg-cc-clock-loop-6001.jpg)

## Track Flags と Sequence の時刻表示

**Tempo、Sequence、Band** のヘッダーを順に選び、F11 で各 **Track Properties > Flags > Use Clocktime** をオンにした。Band は Sequence を折りたたむと見える。**TimeSig** の Use Clocktime は灰色で、元の4/4を保持した。原版が保存した SGP で変更を照合すると、3トラックの `trkx` にビット **0x40** が立った。ノートと曲線の値を比較すると、Flags の変更で保存済みのノート位置と長さは変わらなかった。 [3トラックを原版で設定した SGP](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/saved/UI-clock-tracks-6000.sgp)

![Sequence を折りたたむと Band 行まで見える](figures/seg-cc-clock-track-order.jpg)
![Sequence Track の Flags。Use Clocktime を切り替える前](figures/seg-cc-clock-seq-clock-off.jpg)
![Sequence Track の Use Clocktime をオン](figures/seg-cc-clock-seq-clock-on.jpg)
![Tempo Track の Use Clocktime をオン](figures/seg-cc-clock-tempo.jpg)
![TimeSig Track の Use Clocktime は無効で灰色](figures/seg-cc-clock-timesig.jpg)
![Band Track の Use Clocktime をオン](figures/seg-cc-clock-band.jpg)

同じ C5 の最初の2音は、保存上の開始値が **384** と **3456**。先頭の2音の間隔は120 BPM の音楽時刻で **2.000秒**、3トラックを時計時刻にして元の値を使うと **3.070秒**（10 msの窓で検出）。時計時刻の録音は、この数値差を **3072 ms** として扱った場合に一致する範囲だった。

以降の素材では、開始、長さ、Reset Duration を **1536 Tick/秒** からミリ秒に換算した。C5（MIDI 60、Velocity 88）の開始は **250、2250、6250 ms**、長さは **500、3292、1375 ms**。曲線の比較には **3000〜4500 ms** の Linear を使い、Pitch Bend **0→6144**、Expression **127→32**。中立への Instant は保存上の長さ **1 ms**。音楽時刻の1 Tick 手前の対照は **9215 Tick**（終点より約0.651 ms前）。同時刻の曲線は原版で保存した並び順にそろえた。 [全条件のヘッダー、ノートと曲線](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/fixture.json) · [ミリ秒 Sequence の生成手順](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/prepare_clock_sequence.py) · [音楽時刻の対照](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/M-Base/output.wav) · [元の数値を保持した時計時刻の対照](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/T-Base/output.wav)

Clocktime でも、ノートと曲線の Properties は **Bar、Beat、Grid、Tick** を表示し続けた。X-Late の Expression レーンで **6000 ms** に相当する Instant を選ぶと淡黄色のレーンになり、Properties の Start Time は **2・4・4・48**、End Time は **2・4・4・49**、値は **127→127**。Status Bar の Curve は **00:03.906**。録音上は Loop End **6001 ms** の手前でこの中立値の効果が出た。

![Clocktime を設定した Sequence でもノートの欄は Bar、Beat、Grid、Tick](figures/seg-cc-clock-raw-note.jpg)
![縦にスクロールして PBend と Expression のレーンを表示](figures/seg-cc-clock-lanes.jpg)
![6000 ms の Expression Instant を選択。Curve は 3.906 秒と表示](figures/seg-cc-clock-expression.jpg)

## 長さとトラック設定による再生の違い

Play From Start を使い、120.00 BPM、**x100%**。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。Elapsed は撮影時の値。録音で検出した開始時刻は先頭のC5を基準にした。

| 設定 | 試行 | 画面の自然終了 | 録音 |
| --- | --- | ---: | --- |
| 時計時刻ループ、4 Bars、トラックは音楽時刻 | C-Base | 14.008秒 | 左右の PCM は0。 [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/C-Base/output.wav) |
| 時計時刻ループ、8秒、トラックは音楽時刻 | R-Base | 16.009秒 | ピーク **0.0000954**。C5 の持続を検出せず。 [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/R-Base/output.wav) |
| 時計時刻ループ、4 Bars、3トラックと Sequence を換算 | X-Mixed | 14.007秒 | 0.250 ／ 2.250 ／ 6.250 ／ 10.250 ／ — 秒。末尾の C5 を検出せず。 [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Mixed/output.wav) |
| 時計時刻ループ、8秒、3トラックと Sequence を換算 | X-Base | 16.005秒 | 0.255 ／ 2.255 ／ 6.255 ／ 10.255 ／ 14.255 秒。末尾の C5 まで発音。 [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Base/output.wav) |

X-Mixed と X-Base は同じトラックと曲線を使い、Segment の長さの指定だけが異なる。4 Bars の条件は3周目のループ終点で終了し、8秒の条件はその先に進んだ。

![トラックの時計時刻を使わない 4 Bars の対照は Elapsed 14.008 秒で終了](figures/seg-cc-clock-no-track-clock.jpg)
![トラックの時計時刻を使わない 8 秒の対照は Elapsed 16.009 秒で終了](figures/seg-cc-clock-no-track-clock-length.jpg)
![時計時刻トラックと 4 Bars の組合せ。Elapsed 14.007 秒、Offset 0](figures/seg-cc-clock-mixed-length.jpg)
![時計時刻トラックと 8 秒の長さ。Elapsed 16.005 秒、Offset 0](figures/seg-cc-clock-full-length.jpg)

## 終点の1 ms前後と Reset

**2周目と3周目のループ内の C5**、および **ループ後の C5** の、各発音予定時刻から **+0.43秒**を比較した。表示は周波数と、Linear 曲線なしの X-Base に対する同じ位置の RMS 比。PChannel と Band は共通。Instant の列は **Pitch Bend ／ Expression** の開始時刻。

| 条件 | Loop End（ms） | Instant（ms） | 2周目 | 3周目 | ループ後 | 録音 |
| --- | ---: | ---: | --- | --- | --- | --- |
| Linear なし | 6000 | — | 261.5 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | 261.6 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Base/output.wav) |
| Linear のみ | 6000 | — | 285.1 Hz / −24.6 dB | 285.1 Hz / −24.6 dB | 285.1 Hz / −24.6 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Carry/output.wav) |
| 終点の250 ms手前 | 6000 | 5750／5750 | 261.5 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Tail/output.wav) |
| 終点の1 ms手前 | 6000 | 5999／5999 | 261.5 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Before/output.wav) |
| 終点と同時刻 | 6000 | 6000／6000 | 285.1 Hz / −24.6 dB | 285.1 Hz / −24.6 dB | 261.5 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Exact/output.wav) |
| 終点の1 ms後 | 6000 | 6001／6001 | 285.1 Hz / −24.6 dB | 285.1 Hz / −24.6 dB | 261.5 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-After/output.wav) |
| 終点を1 ms延長 | 6001 | 6000／6000 | 261.6 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | 261.6 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Late/output.wav) |
| PBend だけ終点手前 | 6000 | 5999／6000 | 261.6 Hz / −23.9 dB | 261.4 Hz / −23.9 dB | 261.6 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Split/output.wav) |
| Enable Reset のみ | 6000 | — | 285.0 Hz / −24.6 dB | 285.1 Hz / −24.6 dB | 285.0 Hz / −24.6 dB | [WAV](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/X-Property/output.wav) |

- **5999 ms** の Instant を置くと、Loop End **6000 ms** の次の周の C5 が約262 Hzと基準レベルに戻った。**6000 ms** または **6001 ms** に置くと、次の周は約285 Hz・約−24.6 dB。ループが終わってからの C5 は中立。
- Instant の時刻を **6000 ms** に固定し、Loop End だけ **6001 ms** に変更すると、次の周の C5 も中立に戻った。
- **Pitch Bend 5999 ms／Expression 6000 ms** では、次の周は約262 Hzに戻り、RMS は約−24 dB。Pitch Bend の中立化と、低い Expression の引継ぎを同じ C5 で確認した。
- **Enable Reset** のみの条件は Reset 値が Pitch Bend −4096、Expression 96、保存した Reset Duration は5000 ms。2回の折り返しとループ後にも Linear の終値に対応する音高とレベルが残った。
- 音楽時刻の **終点の1 Tick手前**でも、2周目 **261.5 Hz / 0.0 dB**、3周目 **261.6 Hz / 0.0 dB**、ループ後 **261.6 Hz / 0.0 dB** と中立に戻った。レベルは音楽時刻の Linear なしの対照と比較した。 [音楽時刻の1 Tick手前の録音](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audio/M-Tick/output.wav)

下の6枚は X-Split。赤い位置線と Offset は2回、第4小節手前から第2小節付近に戻り、3周目に終点を越えた。青い光と大きい黒い矢印は操作ツールの表示。

![1回目の折り返し前。Elapsed 5.708 秒、Offset 5.707 秒](figures/seg-cc-clock-before-wrap-one.jpg)
![1回目の折り返し後。Elapsed 6.470 秒、Offset 2.469 秒](figures/seg-cc-clock-after-wrap-one.jpg)
![2回目の折り返し前。Elapsed 9.600 秒、Offset 5.645 秒](figures/seg-cc-clock-before-wrap-two.jpg)
![2回目の折り返し後。Elapsed 10.687 秒、Offset 2.686 秒](figures/seg-cc-clock-after-wrap-two.jpg)
![最後の周を抜けた後。Elapsed 14.622 秒、Offset 6.621 秒](figures/seg-cc-clock-after-loop.jpg)
![自然終了。Elapsed 16.003 秒、Offset 0、緑の再生ボタン](figures/seg-cc-clock-natural-end.jpg)

## 記録と復帰

既定の Windows 出力を48 kHz・32-bit float・ステレオで各22秒採取した。録音の非連続は各回の冒頭に1件、タイムスタンプエラーは0件。比較した C5 は立ち上がりを5 ms単位で検出し、音高と RMS は中心80 msを測った。画面の Elapsed と Offset は撮影時の読み取り値で、録音の時刻と別に扱った。 [録音と窓ごとの値](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/measurements.json) · [録音の測定コード](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/measure_clock_loop.py) · [原版の保存、入力と録音の照合](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/audit.json)

C-Base は Project を閉じる途中で応答が停止した。通常終了の要求後も応答が戻らず、今回の比較用プロセスだけをパスと PID で照合して終了した。他の Project で録音を続け、最後に元の原版コピーを1件起動した。Project を閉じ、x50%、調査用の View 4項目。 [応答しなかった比較用プロセス](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/captures/C-Base-hung-process.json) · [画像の出典、寸法とハッシュ](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/published-figures.json) · [復帰時のプロセス](../../../work/original-gui/SEG-08-12-cc-clock-time-loop/20261116T013522461Z/captures/99-original-processes.json)

![小節長さでトラックが音楽時刻の対照。Project を閉じる途中で Segment2 が残る](figures/seg-cc-clock-unresponsive.jpg)
![作業後の View。調査用4項目にチェック](figures/seg-cc-clock-final-view.jpg)
