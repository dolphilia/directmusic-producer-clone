# SEG-08・12　Pitch Bend・Expression のループ折り返しと Reset

[調査計画](README.md) · [直接 Transition と Reset](seg-08-cc-playback-reset.md) · [ループ・端点・境界停止](seg-12-loop-boundary.md) · [固定入力](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/fixture.json) · [測定結果](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/measurements.json) · [照合結果](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー1件。親と Segment の子ウィンドウを最大化した。Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示。全景は1280×752 px、Properties は391×200 px。青い光と黒い矢印は操作ツールの表示。座標の原点は各画像の左上。

## 再生素材とループ設定

4/4・120 BPM、試聴速度100%、4小節の Segment1。PChannel 0 の先頭に Band0（Ocarina）を置いた。同じ C5（MIDI 60、Velocity 88）を3件入れた。Segment 先頭の短い音は0.250〜0.750秒、ループ本体の音は2.250〜5.542秒、ループを出た後の音は6.250〜7.625秒。全条件で Segment 先頭に Pitch Bend 0 と Expression 127 の中立値を置いた。1小節150 px、ループ始点 x=424、終点 x=724。

Project Tree の Segment1 を選び、F11 で **Segment Properties**、**Loop** を開く。Repeat は2、Infinite はオフ、Loop Start は 2・1・1・0、Loop End は 4・1・1・0。保存値は長さ12,288クロック、Repeat 2、始点3,072、終点9,216。再生は2秒でループ範囲に入り、通算6秒と10秒の2回折り返す。3周目では14秒に同じ終点を越える。全長は16秒。 [固定入力の生成](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/prepare_loop.py) · [終点250 ms手前の固定 SGP](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/inputs/tail/Project2/Segment1.sgp)

測定対象の Linear 曲線は3.000〜4.500秒。Pitch Bend は画面の0→6144、Expression は127→32。中立値へ戻す追加曲線は長さ1クロックで、プロパティの Type は **Instant**。置く位置はループ始点2.000秒、始点の500 ms後、終点の250 ms手前、終点6.000秒、終点の125 ms後を比較した。別条件では追加曲線を省き、Linear 曲線の **Enable Reset** をオンにして Pitch Bend −4096、Expression 96、Reset Duration 5.000秒を設定した。

![基準。C5 の3音と空に見える CC レーン](figures/seg-cc-loop-01-baseline.jpg)
![Start at は第1小節、Length は4 Bars](figures/seg-cc-loop-02-segment-properties.jpg)
![Repeat 2、始点は第2小節、終点は第4小節の頭](figures/seg-cc-loop-03-loop-properties.jpg)
![ループ中の Pitch Bend と Expression。追加の Instant 曲線を省いた対照](figures/seg-cc-loop-04-carry-editor.jpg)
![第2小節の頭に中立の Instant。Expression は縦の青線](figures/seg-cc-loop-05-head-editor.jpg)
![第4小節の手前に中立の Instant。PBend は中心線の小さな印](figures/seg-cc-loop-06-tail-editor.jpg)
![第4小節線と同じ位置に中立の Instant](figures/seg-cc-loop-07-at-end-editor.jpg)
![第4小節線の1グリッド右に中立の Instant](figures/seg-cc-loop-08-after-end-editor.jpg)
![Linear の Reset タブ。PBend −4096、Duration は2小節2拍](figures/seg-cc-loop-09-curve-reset.jpg)
![第2小節の頭から1拍後に中立の Instant](figures/seg-cc-loop-10-head-late-editor.jpg)

## 位置線と折り返し

Transport Controls の **Play From Start** (174, 88) をクリック。左端のボタンが **Stop Immediate** の表示に替わる。同じ位置にポインターを置いておくとツールチップが出る。再生位置の縦線はルーラー、ピアノロール、CC、Bands を通り、白い下部まで伸びる。縦線は通常赤く、縦グリッドと重なったフレームでは画面上部に青緑が見えた。再生中のノートと曲線の位置は変わらなかった。

下表は終点手前に中立の Instant を置いた試行の Status Bar。**Elapsed** が増え続けるあいだ、**Offset** は終点近くから2秒台へ2回戻った。3回目はそのまま第4小節に進み、全体の自然終了で Offset が0に戻った。

| 状態 | Elapsed 秒 | Offset 秒 |
| --- | ---: | ---: |
| 1回目の折り返し前 | 5.992 | 5.990 |
| 折り返し直後 | 6.224 | 2.223 |
| 2回目の折り返し前 | 9.819 | 5.817 |
| 折り返し直後 | 10.190 | 2.189 |
| 最終周で終点を越えた直後 | 14.230 | 6.229 |
| 自然終了 | 16.005 | 0.000 |

![1回目の折り返し直前。第4小節の線に重なる](figures/seg-cc-loop-11-before-wrap-one.jpg)
![1回目の折り返し直後。第2小節の頭付近に戻る](figures/seg-cc-loop-12-after-wrap-one.jpg)
![2回目の折り返し前。中立 Instant のすぐ右を通過](figures/seg-cc-loop-13-before-wrap-two.jpg)
![2回目の折り返し後。Elapsed は10.190秒、Offset は2.189秒](figures/seg-cc-loop-14-after-wrap-two.jpg)
![最終周でも同じ第4小節線に近づく](figures/seg-cc-loop-15-last-pass-before-end.jpg)
![同じ終点を過ぎてループを抜ける。Offset 6.229秒](figures/seg-cc-loop-16-after-exit.jpg)
![第4小節のノートを再生中](figures/seg-cc-loop-17-outro-playing.jpg)
![自然終了。赤い縦線が先頭に戻り、再生ボタンが緑](figures/seg-cc-loop-18-natural-end.jpg)

## 2周目・3周目とループ後の発音

Windows の既定出力を48 kHz・32-bit float・ステレオで録音した。先頭の短い C5 を時刻0.250秒の基準にし、各 C5 の立ち上がりを5 ms単位で検出。ループ本体の発音は初回2.25秒付近、2周目6.26秒付近、3周目10.26秒付近。ループ後は14.25秒付近だった。画面 Offset と録音の通算時刻は別々に記録した。 [測定コード](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/measure_loop.py)

表の秒は各 C5 の発音予定時刻からの経過。中心80 msの音高と、曲線なしの対照の同じ窓に対する RMS 比を示す。中立の C5 は約262 Hz。2つの Linear 曲線の終値が残った C5 は約285 Hz・−27〜−29 dB。音量差には Pitch Bend による波形の変化も含まれる。

| 条件 | 1周目 +0.43秒 | 2周目 +0.15秒 | 2周目 +0.43秒 | 3周目 +0.43秒 | ループ後 +0.43秒 | 録音 |
| --- | --- | --- | --- | --- | --- | --- |
| 曲線なし | 261.6 Hz / 0.0 dB | 261.8 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | 261.4 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/baseline/output.wav) |
| 追加なし | 261.6 Hz / 0.0 dB | 285.1 Hz / −28.6 dB | 285.2 Hz / −26.7 dB | 285.1 Hz / −26.7 dB | 285.1 Hz / −26.7 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/carry/output.wav) |
| 始点 2.000秒 | 261.6 Hz / 0.0 dB | 261.8 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | 261.6 Hz / 0.0 dB | 285.1 Hz / −26.7 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/head/output.wav) |
| 始点の500 ms後 | 261.5 Hz / 0.0 dB | 285.0 Hz / −28.5 dB | 261.9 Hz / 0.9 dB | 261.8 Hz / 0.8 dB | 285.2 Hz / −26.6 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/head-late/output.wav) |
| 終点の250 ms手前 | 261.4 Hz / 0.0 dB | 261.8 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | 261.5 Hz / 0.0 dB | 261.6 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/tail/output.wav) |
| 終点と同位置 | 261.5 Hz / 0.0 dB | 285.1 Hz / −28.5 dB | 285.1 Hz / −26.7 dB | 285.1 Hz / −26.7 dB | 261.4 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/at-end/output.wav) |
| 終点の125 ms後 | 261.6 Hz / 0.0 dB | 285.0 Hz / −28.7 dB | 285.1 Hz / −26.7 dB | 285.2 Hz / −26.7 dB | 261.5 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/after-end/output.wav) |
| Enable Reset のみ | 261.5 Hz / 0.0 dB | 285.3 Hz / −28.6 dB | 285.3 Hz / −26.7 dB | 285.1 Hz / −26.6 dB | 285.2 Hz / −26.7 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/reset-property/output.wav) |
| PBend は手前、Expression は終点 | 261.5 Hz / 0.0 dB | 261.7 Hz / −24.2 dB | 261.6 Hz / −24.0 dB | 261.5 Hz / −24.0 dB | 261.5 Hz / 0.0 dB | [WAV](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audio/tail-expression-at-end/output.wav) |

- **追加なし**では、1周目冒頭の音は中立値、2周目と3周目の冒頭の音は前周の終値で発音した。各周とも Linear 曲線に入ると、同じ C5 の音高とレベルがもう一度曲線に従う。
- **ループ始点**に置くと、2周目と3周目は中立値で始まった。最後の周を抜けた後の音には、その周の Linear の終値が残った。
- **ループ始点から500 ms後**に置くと、2周目と3周目の音は終値で立ち上がり、同じ持続音の途中で約262 Hzに戻った。Instant は本体の C5 発音位置より250 ms後にある。
- **終点の250 ms手前**では、次の周とループ後がともに中立値。**終点と同位置**・**終点より125 ms後**では、次の周に終値が残り、3周目に終点を越えてから中立値が反映された。
- **Enable Reset のみ**では、この有限ループで2周目・3周目およびループ後に Linear の終値が残った。同じ Reset 値を指定した前回の直接 Transition では、曲線通過後に切替先の音高と音量が Reset 値へ変わった。 [直接 Transition との比較](seg-08-cc-playback-reset.md#transition-と-reset-duration)

![追加曲線なし。1周目、位置線が Linear の範囲を進む](figures/seg-cc-loop-19-carry-ramp.jpg)
![追加曲線なし。最初の折り返し後の表示](figures/seg-cc-loop-20-carry-second-pass.jpg)
![始点に中立値を置いた条件の2周目](figures/seg-cc-loop-21-head-second-pass.jpg)
![始点から1拍後に中立値を置いた条件。2周目の音の冒頭](figures/seg-cc-loop-22-head-late-note-start.jpg)
![2周目の同じ音が続く間に中立 Instant を通過](figures/seg-cc-loop-23-head-late-within-note.jpg)
![終点と同位置の Instant に近づく](figures/seg-cc-loop-24-exact-before-wrap.jpg)
![終点と同位置の条件で2周目へ。録音では前周の終値](figures/seg-cc-loop-25-exact-second-pass.jpg)
![最後の周で同じ終点を越え、中立値の音を鳴らす](figures/seg-cc-loop-26-exact-outro.jpg)
![終点より後ろに置いた条件で2周目へ。録音では前周の終値](figures/seg-cc-loop-27-outside-second-pass.jpg)
![3周目で終点より後ろの Instant を越え、録音では中立値](figures/seg-cc-loop-28-outside-outro.jpg)
![Enable Reset のみの条件。2周目の音に終値が残る](figures/seg-cc-loop-29-property-second-pass.jpg)

## Expression だけを終点へ移す

終点手前の専用コピーで、(706, 519) の細い青線をクリック。選択中の Expression レーンは淡黄色、線は赤になる。F11 の **Curve(s)** では Type **Instant**、Start Value と End Value はともに127。開始 3・4・3・0 と終了 3・4・3・1 の差は1 Tick。

Curve Properties の Start Time で Bar を4、Beat を1、Grid を1に変えた。各欄の確定は Tab。開始は 4・1・1・0、終了は 4・1・1・1 に移った。Properties を閉じると赤い縦線が第4小節線に重なる。Pitch Bend の小さな印は元の位置に残る。Status Bar の Curve は 00:00:06.000。Ctrl+S 後、Project を閉じて開き直し、(725, 519) から同じ Expression を F11 で確認した。

保存した2状態を比較すると、Expression の開始だけが8,832から9,216クロックへ変わった。Pitch Bend の Instant は8,832。ノート、Linear 2件、ループ端点、Repeat は一致した。移動後の先頭再生で、2周目と3周目の冒頭は音高が約262 Hzに戻り、RMS は基準より約24 dB低かった。ループ後は音高・RMS とも曲線なしの対照に戻った。 [移動前の SGP](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/saved/tail.sgp) · [移動後の SGP](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/saved/tail-expression-at-end.sgp)

![終点手前の細い Expression を選択。淡黄色のレーンと赤い線](figures/seg-cc-loop-30-select-instant.jpg)
![移動前。Instant、127から127、Duration 1 Tick](figures/seg-cc-loop-31-instant-properties.jpg)
![Start Time の Bar を変更](figures/seg-cc-loop-32-instant-edit-bar.jpg)
![Start Time の Beat を変更](figures/seg-cc-loop-33-instant-edit-beat.jpg)
![Start Time が4・1・1・0、End Time が4・1・1・1](figures/seg-cc-loop-34-instant-at-loop-end.jpg)
![Expression は終点、Pitch Bend は終点手前](figures/seg-cc-loop-35-instant-split.jpg)
![2周目の冒頭。録音の音高は中立、レベルは約−24 dB](figures/seg-cc-loop-36-instant-split-playing.jpg)
![ループ後は両方の中立値の効果が出る](figures/seg-cc-loop-37-instant-split-outro.jpg)
![Project を開き直しても4・1・1・0と1 Tickを復元](figures/seg-cc-loop-38-instant-readback.jpg)

## 記録と範囲

基準を含む9本を録音した。録音の冒頭には各1件の discontinuity フラグがあり、いずれも最初のノートより前だった。録音時刻、5つの発音位置、各条件の折り返し結果、作業コピーの保存値、掲載全画像と撮影原本の一致を照合した。 [実行記録](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/run.json) · [画像対応表](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/published-figures.json) · [照合コード](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/audit_loop.py)

Alternate Tempo を試験前の x50% に戻し、Project を閉じた。View のチェックは4項目。原版コピー1プロセスで待機。今回の範囲は音楽時刻の有限ループ、1 PChannel、同一の埋め込み Band。この時点で残っていた Clock Time の折り返しと、音楽時刻のループ終点の直前1クロックは後の録音で追試した。 [Clock Time ループと CC Reset](seg-08-12-clock-time-cc-reset.md)Pattern Part の CC と Variation の組み合わせは別の単一 PChannel の試験で比較した。 [Pattern Part の CC と Variation](seg-14-pattern-cc-variation-audio.md) [最後のウィンドウ一覧](../../../work/original-gui/SEG-08-cc-loop-reset/20261115T080227549Z/captures/final-windows.json)

![View のチェック4項目](figures/seg-cc-loop-39-view.jpg)
![試聴速度 x50% に戻した待機画面](figures/seg-cc-loop-40-idle.jpg)

