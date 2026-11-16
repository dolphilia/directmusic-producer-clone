# SEG-14　複数の Pattern Part と PChannel ごとの発音

[調査計画](README.md) · [単一 PChannel での前回の比較](seg-14-pattern-cc-variation-audio.md) · [リンク中の CC と Var Switch Point](seg-14-pattern-controls.md) · [試験素材](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/fixture.json) · [測定結果](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/measurements.json)

2026-11-16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の作業用コピー。採取ウィンドウ 1166×352 px。スクリーンキーボードと重ならない位置に移動した。黒い矢印と青い光は操作ツールの表示。

## Part の選択と PChannel

**SegmentPattern** は10小節、1/4、1拍4グリッド、100 BPM。Part A にキー60（C5）、Part B にキー69（A5）。両方とも Fixed、Velocity 88、開始384 Tick、終了7296 Tick。Band の楽器はともに Ocarina。基本の条件は **PChannel 11、Pan 0** と **PChannel 12、Pan 127**。同じ PChannel の条件は、両 Part を **PChannel 11、Pan 64** にそろえた。各 Part の GUID は別で、A と B のノート・曲線は別のレコード。

Part A の右端のマイナスを押すと Piano Roll がたたまれ、すぐ下に Part B のヘッダーが現れた。Part B のヘッダーを押して **F11** を開き、**Part** タブの **Name** と **PChannel** を読んだ。Properties を開いたまま A のヘッダーへ移ると同じタブが A の値に切り替わった。

レーンを確認する間は Output Status と書き出しの段を隠した。Timeline の縦スクロールで A の **CC: PBend** と B の **CC: 11 Expression** に移り、青い曲線上をクリックすると赤くなって黒いハンドルが現れた。F11 の曲線 Properties は、開始 **3・1・3・0**、終了 **6・1・1・0** を表示した。

![作業 Project の SegmentPattern。Part A が展開されている](figures/pat-multi-01-m01-editor-observed-0.jpg)

![マイナスで A をたたむと直下に B が見える](figures/pat-multi-02-08-both-part-headers-0.jpg)

![B のヘッダーから F11。最初は Pattern タブ](figures/pat-multi-03-09-part-b-properties-1.jpg)

![Part タブの Part B と PChannel 12](figures/pat-multi-04-09-part-b-properties-tab-1.jpg)

![A のヘッダーへ移ると同じタブに Part A と PChannel 11](figures/pat-multi-05-09-part-a-properties-tab-1.jpg)

![View から Wave/MIDI Export Toolbar を表示](figures/pat-multi-06-10-export-bar-view-1.jpg)

![M01.mid を指定し、MIDI の書き出しを待機](figures/pat-multi-07-m01-armed-0.jpg)

![M01 の Part A。CC: PBend の上りを青く表示](figures/pat-multi-08-29-part-a-lanes-observed-0.jpg)

![上り曲線の選択で赤くなり、黒いハンドルが出る](figures/pat-multi-09-29-part-a-pitch-properties-0.jpg)

![PBend の Start Value 0、End Value 6144、Linear](figures/pat-multi-10-29-part-a-pitch-properties-1.jpg)

![M01 の Part B。CC: 11 Expression の下りを青く表示](figures/pat-multi-11-30-part-b-expression-observed-0.jpg)

![下り曲線を選択して F11。選択した曲線と Properties](figures/pat-multi-12-30-part-b-expression-properties-0.jpg)

![Expression の Start Value 127、End Value 32、Linear](figures/pat-multi-13-30-part-b-expression-properties-1.jpg)

![Expression の Variation 1〜4 の所属](figures/pat-multi-14-30-part-b-expression-variations-1.jpg)

## 曲線を変えた比較

全条件で各 Part に発音前192 Tickの中立値を置いた。Pitch Bend は8,192（画面で0）、Expression は127。長い曲線は **1920〜3840 Tick（Segment の1.50〜3.00秒）** の Linear。Pitch Bend は8,192→14,336（画面で0→6,144）、Expression は127→32。長い曲線とノートは有効な Variation 1〜4 すべてに所属。A00・B00・A01・B01 は片方の Part のノート1件だけを除き、各 Part の曲線と割り当ては残した。

全条件で **Play From Start** を使い、Wave/MIDI Export Toolbar の MIDI と、Windows の既定出力を **WASAPI ループバック**で取得した48 kHz・ステレオ・32-bit float の WAV を同じ再生から採取。WAV の各音は、Note On の推定時刻から合わせた0.16秒窓で、キー60・69付近の基本周波数とピーク振幅を測った。WAV の振幅は対象の周波数成分を表す。録音はステレオのミックスで、左右に他方の音の成分も測定された。 [測定コード](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/measure_multipart.py) · [素材生成コード](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/prepare_multipart.py)

| 条件 | MIDI の長い曲線 | A の周波数・振幅 | B の周波数・振幅 |
| --- | --- | ---: | ---: |
| **M00** 両 Part、中立値のみ [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/M00/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/M00.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/M00/output.wav) | 中立値のみ | 261.53 Hz / -16.19 dBFS | 439.93 Hz / -16.43 dBFS |
| **M01** A に Pitch Bend、B に Expression [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/M01/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/M01.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/M01/output.wav) | Ch. 11 Pitch、Ch. 12 CC11 | 285.10 Hz / -19.34 dBFS | 439.93 Hz / -40.51 dBFS |
| **M02** A に Expression、B に Pitch Bend [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/M02/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/M02.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/M02/output.wav) | Ch. 11 CC11、Ch. 12 Pitch | 261.56 Hz / -40.29 dBFS | 479.47 Hz / -19.74 dBFS |
| **A00** A の音だけ、中立値のみ [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/A00/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/A00.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/A00/output.wav) | 中立値のみ | 261.51 Hz / -16.20 dBFS | — / -98.66 dBFS |
| **B00** B の音だけ、中立値のみ [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/B00/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/B00.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/B00/output.wav) | 中立値のみ | — / -91.53 dBFS | 439.92 Hz / -16.43 dBFS |
| **A01** A の音だけ、曲線は M01 と同じ [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/A01/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/A01.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/A01/output.wav) | Ch. 11 Pitch、Ch. 12 CC11 | 285.10 Hz / -19.34 dBFS | — / -96.60 dBFS |
| **B01** B の音だけ、曲線は M01 と同じ [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/B01/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/B01.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/B01/output.wav) | Ch. 11 Pitch、Ch. 12 CC11 | — / -110.26 dBFS | 439.94 Hz / -40.53 dBFS |
| **S00** 両 Part を PChannel 11、中立値のみ [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/S00/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/S00.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/S00/output.wav) | 中立値のみ | 261.52 Hz / -18.30 dBFS | 439.92 Hz / -18.76 dBFS |
| **S01** 両 Part を PChannel 11、曲線は M01 と同じ [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/S01/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/S01.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/S01/output.wav) | Ch. 11 Pitch、Ch. 11 CC11 | 285.08 Hz / -46.56 dBFS | 479.11 Hz / -47.15 dBFS |
| **Q11** M01 の Output Status で 11 のみ試聴 [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/M01/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/Q11.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/Q11/output.wav) | Ch. 11 Pitch、Ch. 12 CC11 | 285.10 Hz / -19.36 dBFS | — / -91.62 dBFS |
| **Q12** M01 の Output Status で 12 のみ試聴 [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/M01/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/Q12.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/Q12/output.wav) | Ch. 11 Pitch、Ch. 12 CC11 | — / -106.75 dBFS | 439.99 Hz / -40.52 dBFS |
| **Q00** M01 の Output Status で全項目を再度オン [SGP](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/inputs/M01/PatternExtra/SegmentPattern.sgp)・[MIDI](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/midi/Q00.mid)・[WAV](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/audio/Q00/output.wav) | Ch. 11 Pitch、Ch. 12 CC11 | 285.11 Hz / -19.31 dBFS | 439.95 Hz / -40.53 dBFS |

表は曲線の終了後、Segment の **3.30秒** の測定値。A は WAV の左、B は右。dBFS は対象周波数のピーク振幅を表す。MIDI の Note On と Note Off は発音のある全試行で384・7296 Tick。

- **M01** では Ch. 11 に Pitch Bend 63件、Ch. 12 に CC11 33件。A は **261.53 → 285.10 Hz**。B は **439.93 Hz** を保ち、ピーク振幅が **24.09 dB** 下がった。**M02** では Ch. 11 が CC11、Ch. 12 が Pitch Bend になり、A は同じ周波数付近で24.09 dB下がり、B は **439.93 → 479.47 Hz** になった。
- **A00・B00・A01・B01** の片音の録音で、鳴らした音の周波数とピーク振幅は、それぞれ対応する同時再生とほぼ一致した。A01・B01 はノートがない側の曲線も MIDI に出た。
- **S01** では曲線を別の Part に置いたまま、PChannel を11にそろえた。MIDI では2音と両曲線が Ch. 11 に出た。**S00** と比べると A は **261.52 → 285.08 Hz**、B は **439.92 → 479.11 Hz** へ上がった。ピーク振幅は A が **28.25 dB**、B が **28.39 dB** 下がった。2音とも同じチャンネルの Pitch Bend と Expression の効果を受けた。

![M00 の再生。両 Part の中立値の対照](figures/pat-multi-15-m00-ramp-0.jpg)

![M01 の再生。Part A を折りたたんだ状態](figures/pat-multi-16-m01-ramp-0.jpg)

![M02 の再生。Pitch Bend と Expression を入れ替えた入力](figures/pat-multi-17-m02-ramp-0.jpg)

![A00 の再生。Part A の中立値の対照](figures/pat-multi-18-a00-ramp-0.jpg)

![B00 の再生。Part B の中立値の対照](figures/pat-multi-19-b00-ramp-0.jpg)

![A01 の再生。Part A のノートだけが鳴る入力](figures/pat-multi-20-a01-ramp-0.jpg)

![B01 の再生。Part B のノートだけが鳴る入力](figures/pat-multi-21-b01-ramp-0.jpg)

![S00 の再生。両 Part を PChannel 11 にまとめた中立値の対照](figures/pat-multi-22-s00-ramp-0.jpg)

![S01 の再生。両 Part を PChannel 11 にまとめた曲線ありの条件](figures/pat-multi-23-s01-ramp-0.jpg)

## Output Status で片方を試聴

M01 を開き直し、View の **Output Status** をオンにした。今回の配置では Transport の下、Wave/MIDI Export の上に1段増えた。前に使ったチャンネルも含め、1、2、11、12、13 のボタンが並んだ。

1. **12 を1回クリック**すると、12 の文字が薄くなった。もう一度押して戻した。
2. **11 をダブルクリック**すると、11 を残して他のボタンが灰色になった。Q11 の再生では11の黄色いメーターが点灯し、スペクトルでは A の発音を確認した。
3. 11 をもう一度ダブルクリックして全項目を戻し、次に **12 をダブルクリック**した。Q12 の再生では12が点灯し、B の発音を確認した。再度12をダブルクリックした Q00 は、11 と12の両方が点灯した。
4. **11 を右クリック**すると、現在の名前「11」を選択した状態で **Edit PChannel Name** が開いた。Cancel で閉じた。 [原版ヘルプの Output Status Toolbar](../../../../../work/analysis/help/htm/outputstatustoolbar.htm)

Q11、Q12 の MIDI は対応する片音の **A01、B01 と全バイト一致**した。ミュートされた側は Note On と Note Off が消え、曲線のイベントは残った。3.30秒の測定では、ミュートした側の周波数帯のピーク振幅が **Q11 で51.11 dB、Q12 で87.41 dB** 低かった。Q00 の MIDI は **M01 と全バイト一致**し、録音の周波数と振幅も両音で再現した。

![録音のツールバーを表示し、View にある Output Status を選ぶ](figures/pat-multi-24-20-output-view-observed-1.jpg)

![Transport の下に Output Status の段。番号11・12が並ぶ](figures/pat-multi-25-21-output-enabled-0.jpg)

![12を一度押すと12だけ文字が薄くなる](figures/pat-multi-26-22-q12-single-mute-shown-0.jpg)

![12をもう一度押して元に戻す](figures/pat-multi-27-22-q12-restored-0.jpg)

![11をダブルクリック。11を残してほかの番号が灰色](figures/pat-multi-28-23-q11-solo-observed-0.jpg)

![Q11 の再生中。11のボタンに黄色いメーター](figures/pat-multi-29-q11-before-0.jpg)

![11をもう一度ダブルクリックし、全項目が戻る](figures/pat-multi-30-24-q11-solo-cancelled-0.jpg)

![12をダブルクリック。12を残してほかの番号が灰色](figures/pat-multi-31-25-q12-solo-observed-0.jpg)

![Q12 の再生中。12のメーター](figures/pat-multi-32-q12-before-0.jpg)

![12をもう一度ダブルクリックし、全項目が戻る](figures/pat-multi-33-26-q12-solo-cancelled-0.jpg)

![ソロ解除後の再生で11と12が点灯](figures/pat-multi-34-q00-before-0.jpg)

![11 の右クリックで Edit PChannel Name。現在の名前の文字列を選択](figures/pat-multi-35-27-output-name-dialog-1.jpg)

## 終了時の状態

12回の MIDI と WAV を照合した。各 SGP を凍結入力と比較し、試験素材の一致を確認した。ソロを解除し、Output Status と Wave/MIDI Export Toolbar を非表示にした。View は **Project Tree、Standard Toolbar、Status Bar、Transport Controls** の4項目。Alternate Tempo を x50% に戻し、Project を閉じた。画面は元の最大化状態に戻り、開始時と終了時の Producer は同じ1件。 [終了時のウィンドウ](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/captures/final-windows.json) · [終了時のプロセス](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/captures/final-processes.json)

掲載画面 37 枚。 [画像と採取元](../../../work/original-gui/SEG-14-pattern-multipart-audio/20261115T152141938340Z/published-figures.json)

![終了時の View。調査用の4項目だけにチェック](figures/pat-multi-36-97-final-view-1.jpg)

![Project を閉じて x50% に戻した状態](figures/pat-multi-37-98-dismiss-view-0.jpg)
