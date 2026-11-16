# SEG-08　Pitch Bend・Expression の発音と Reset

[調査計画](README.md) · [CC の追加と初回描画](seg-08-cc-curves.md) · [移動・複数選択・レーン高さ](seg-08-cc-drag-selection-height.md) · [試験素材と設定](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/fixture.json) · [測定値](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/measurements.json) · [照合結果](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー1件。親ウィンドウと Segment の子ウィンドウを最大化した。View では Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示。全景は1280×752 px、Curve Properties は391×200 px。青い光と黒い矢印は操作ツールの表示。

## 試験素材と Transport

前回の Project2 を複製し、同じ PChannel 0 に持続音1個を置いた Segment2 を切替先にした。両文書は4/4、Tempo 120.00、試聴速度100%。Segment1 は4小節で MIDI 60（画面の C5）を0.250〜7.583秒に配置。先頭の Band0 で Ocarina を指定した。Segment2 は2小節で MIDI 64 を0.250〜3.500秒に配置した。1小節の描画幅は Segment1 が150 px、Segment2 が96 px。Segment2 は Band と CC イベントを持たない。Segment1 側は全条件で先頭に Pitch Bend 0 と Expression 127 の短い Step を置いた。

測定対象の2曲線は同時刻の Linear。1小節目3拍の 1・3・1・0 から、2小節目2拍の 2・2・1・0 まで。保存値では開始1,536クロック、長さ2,304クロック。120 BPM の画面上で1.000〜2.500秒に相当する。Pitch Bend は画面の 0 → 6144、保存上は8,192 → 14,336。Expression は127 → 32。Reset を有効にした条件では、設定値は Pitch Bend −4096（保存4,096）、Expression 96。短い設定は2,304クロック（1.500秒）、長い設定は7,680クロック（5.000秒）。曲線なし、単独2種、両曲線の Reset オフ・短・長の計6コピーを用意した。 [専用コピーの作成コード](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/prepare.py) · [長い Reset の固定入力](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/inputs/both-long/Project2/Segment1.sgp) · [切替先の固定入力](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/inputs/both-long/Project2/Segment2.sgp)

![基準の Segment1。Ocarina の長い C5 と空に見える2本の CC レーン](figures/seg-cc-audio-01-baseline.jpg)
![Pitch Bend 単独。中心線の上に右上がりの青い面](figures/seg-cc-audio-02-pitch-track.jpg)
![Expression 単独。レーン下端までの青い面が右下がり](figures/seg-cc-audio-03-expression-track.jpg)
![同じ横位置の2曲線。青いノートは1本のまま](figures/seg-cc-audio-04-both-tracks.jpg)
![切替先の Segment2。2小節に持続音1個、Bands 行なし](figures/seg-cc-audio-05-destination.jpg)
![PBend の Curve(s) タブ。開始・終了・Duration と Linear の値](figures/seg-cc-audio-06-pitch-properties.jpg)
![PBend の Reset。−4096、Duration は2小節2拍](figures/seg-cc-audio-07-pitch-reset.jpg)
![Expression の Reset。96、Duration は2小節2拍](figures/seg-cc-audio-08-expression-reset.jpg)
![短い PBend の Reset Duration。0小節3拍](figures/seg-cc-audio-09-short-reset.jpg)

## 同じ持続音の音高とレベル

**Play From Start** 左端のボタン (174, 88) から再生すると赤い位置線が進む。終端まで走らせた4条件では各8秒付近で位置線が先頭へ戻り、ボタンが緑に戻った。Pitch Bend の青い面は中心線の上に伸びる。Expression は開始時にレーン最上部で、終端では左端の高さの約4分の1。再生中も両曲線の形状、ノートの横位置と長さは画面で維持された。

時刻は基準音の最初の立ち上がりを0.250秒に合わせた録音上の推定。各時刻を中心に80 msを測定した。表のレベルは同じ MIDI 60 の基準録音の0.600秒に対する RMS 比。Pitch Bend が有効な録音では、音高の移動に伴うレベル差も観測された。

| 条件 | 0.60秒 | 1.05秒 | 1.50秒 | 2.00秒 | 2.45秒 | 2.70秒 | 6.00秒 | 録音 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 曲線なし | 261.5 Hz / −0.0 dB | 261.5 Hz / −0.0 dB | 261.5 Hz / −0.0 dB | 261.4 Hz / −0.1 dB | 261.5 Hz / −0.0 dB | 261.5 Hz / −0.0 dB | 261.5 Hz / −0.0 dB | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/base-full/output.wav) |
| Pitch Bend のみ | 261.6 Hz / −0.0 dB | 261.8 Hz / 0.1 dB | 269.8 Hz / −3.2 dB | 276.8 Hz / −3.7 dB | 283.9 Hz / −3.5 dB | 285.1 Hz / −3.0 dB | 285.0 Hz / −2.9 dB | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/pitch-full/output.wav) |
| Expression のみ | 261.5 Hz / −0.0 dB | 261.6 Hz / −0.2 dB | 261.5 Hz / −4.6 dB | 261.6 Hz / −11.5 dB | 261.5 Hz / −21.6 dB | 261.5 Hz / −24.1 dB | 261.5 Hz / −24.0 dB | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/expression-full/output.wav) |
| 両曲線・長 | 261.6 Hz / 0.0 dB | 261.9 Hz / −0.1 dB | 270.0 Hz / −8.6 dB | 276.5 Hz / −15.3 dB | 283.3 Hz / −24.9 dB | 285.0 Hz / −27.0 dB | 285.0 Hz / −26.9 dB | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/long-full/output.wav) |

Pitch Bend 単独では、曲線開始前が約261.6 Hz、曲線の終端以降が約285.1 Hz。約149セント上がった。Expression 単独では、同じ区間の音高は約261.5 Hz、レベルは曲線の途中から下がって終端以降は約−24.0 dB。両方を使った連続再生では、曲線が終わっても約285 Hz・−27 dB が持続音の終わりまで続いた。Reset が有効な長い設定で観測した。

![基準音の再生中。赤い再生位置と停止用のボタン](figures/seg-cc-audio-10-base-playing.jpg)
![Pitch Bend の途中。位置線が右上がりの曲線を通る](figures/seg-cc-audio-11-pitch-playing.jpg)
![Expression の途中。同じノートを保持したまま曲線を通る](figures/seg-cc-audio-12-expression-playing.jpg)
![両曲線の途中。両方のレーンを1本の赤い位置線が横切る](figures/seg-cc-audio-13-long-playing.jpg)
![Segment1 の自然終了。緑のボタン、Elapsed 約8秒、Offset は先頭](figures/seg-cc-audio-14-natural-end.jpg)

## Transition と Reset Duration

両エディターを先に開く。Segment1 を **Play From Start** で再生し、Project Tree の論理ノード Segment2 (100, 182) を1回クリックした。タイトルとエディターは Segment1 のまま。Transport のコンボが Segment2 に変わる。Transition (252, 88) を左クリックすると切替を要求でき、切替元に表示された赤い位置線は切替付近で止まる。

試聴の **Transition Options** は Transition の右クリックから開いた。**Use Segment’s Default** をオフにし、Performance Boundary **Immediate**、**Quick Response**、**Cut Off (Regenerate 2ndary Segs)** とした。**Transition at next marker** はオフ、中間の Transition Segment と Transition Pattern はともに **None**。

![変更前。Use Segment’s Default がオンで境界選択が灰色](figures/seg-cc-audio-15-transition-default.jpg)
![境界コンボを展開。Immediate と Barline を含む](figures/seg-cc-audio-16-transition-choices.jpg)
![Immediate、Quick Response と Cut Off を明示指定](figures/seg-cc-audio-17-transition-immediate.jpg)
![再生中にツリーで Segment2 を選択。タイトルは Segment1、Transport の対象は Segment2](figures/seg-cc-audio-18-select-destination.jpg)
![両曲線が画面上の終端を通過した後で Transition を押す](figures/seg-cc-audio-19-transition-click.jpg)
![切替後も Segment1 のエディターを表示。位置線が切替付近に残る](figures/seg-cc-audio-20-source-cursor-stays.jpg)

音高と RMS は、切替クリック要求の1.30、1.60、1.90、2.20秒後の80 ms窓の平均。レベルの基準は、曲線なしで直接切り替えた Segment2 の同じ区間。**画面 Offset** は切替後に残った切替元の値。**クリック区間** は初音から推定した Segment1 先頭を原点にした、操作 API の呼び出し前後。画面 Offset と録音基準の秒は異なる。時間窓の判定には、操作の時刻と画面に残った位置をそれぞれ記録した。

| Reset | 画面 Offset | クリック区間 | 切替先の音高 | 切替先の RMS | 対応する状態 | 録音 |
| --- | --- | --- | --- | --- | --- | --- |
| 曲線なし・基準 | 3.219秒 | 2.973〜3.092秒 | 329.5 Hz | 0.0 dB | 先頭の Step | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/base-direct/output.wav) |
| オフ | 2.218秒 | 1.904〜2.028秒 | 352.9 Hz | −20.9 dB | 曲線途中の状態 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/off-early/output.wav) |
| 短 1.500秒 | 1.796秒 | 1.488〜1.596秒 | 311.0 Hz | −11.4 dB | Reset 値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/short-early/output.wav) |
| 長 5.000秒 | 1.749秒 | 1.461〜1.571秒 | 311.0 Hz | −11.4 dB | Reset 値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/long-early/output.wav) |
| オフ | 3.188秒 | 2.953〜3.072秒 | 359.3 Hz | −29.6 dB | 曲線の終値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/off-late/output.wav) |
| 短 1.500秒 | 3.169秒 | 2.937〜3.040秒 | 311.0 Hz | −11.4 dB | Reset 値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/short-late/output.wav) |
| 長 5.000秒 | 3.219秒 | 2.979〜3.096秒 | 311.0 Hz | −11.4 dB | Reset 値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/long-late/output.wav) |
| 短 1.500秒 | 3.619秒 | 3.371〜3.506秒 | 311.0 Hz | −11.4 dB | Reset 値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/short-at-3-6/output.wav) |
| 短 1.500秒 | 4.050秒 | 3.792〜3.925秒 | 359.2 Hz | −29.6 dB | 曲線の終値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/short-before-four/output.wav) |
| 長 5.000秒 | 4.978秒 | 4.750〜4.865秒 | 311.0 Hz | −11.4 dB | Reset 値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/long-after-four/output.wav) |
| 短 1.500秒 | 4.998秒 | 4.740〜4.873秒 | 359.3 Hz | −29.6 dB | 曲線の終値 | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/short-after-four/output.wav) |

Reset オフでは、曲線途中で切り替えると切替時点付近の効果が残る。曲線通過後は切替先で約359.3 Hz、−29.6 dB。Reset がかかった条件では切替先が約311.0 Hz、−11.4 dB になった。基準の329.5 Hzに対して約100セント低く、設定した Pitch Bend −4096 と整合する。Expression の96と32に対応する条件の間には約18.1 dBの差があった。

短い Reset Duration は1.500秒。2.500秒の曲線終端を過ぎ、画面 Offset 3.619秒の切替でも Reset がかかった。4.050秒と4.998秒では両曲線の終値に対応する発音を観測した。長い設定では画面 Offset 4.978秒でも Reset がかかった。タブ下部の説明には、曲線の途中と曲線終了後の期間で Cut Off が起きたときに Reset するとある。原版ヘルプの Reset Tab は曲線の開始から数えると記載している。今回の発音と画面は、曲線終了後を含むタブの説明に沿う。4秒ちょうどの扱いは未測定。 [原版ヘルプの Reset Tab](../../../../../work/analysis/help/htm/resettab.htm)

![短い設定で曲線途中に切替。Offset は約1.80秒](figures/seg-cc-audio-21-short-during.jpg)
![短い設定で曲線の右端を通過。Offset は約3.17秒](figures/seg-cc-audio-22-short-after-curve.jpg)
![短い設定で Reset がかかった回。Offset は3.619秒](figures/seg-cc-audio-23-short-still-active.jpg)
![短い設定で終値の効果が残った回。Offset は4.050秒](figures/seg-cc-audio-24-short-no-longer-active.jpg)
![短い設定で終値の効果が残った回。Offset は4.998秒](figures/seg-cc-audio-25-short-outside-window.jpg)
![長い設定で Reset がかかった回。Offset は4.978秒](figures/seg-cc-audio-26-long-still-active.jpg)

## Stop Immediate と次の先頭再生

両曲線を通過した画面 Offset 約3.2秒で **Stop Immediate** を押した。Transport の左端は緑の再生ボタンに戻り、赤い位置線は停止位置に残った。停止後にツリーで対象を選び、**Play From Start** を押した。ここでは Transition を押さない。

秒は再開クリック要求から。レベルの基準は前の表と共通の MIDI 60 の基準録音。

| 経路 | 0.85・1.05秒の平均音高 | 0.85秒 | 1.05秒 | 1.90秒 | 2.20秒 | 録音 |
| --- | --- | --- | --- | --- | --- | --- |
| オフで停止 → Segment2 | 330.7 Hz | −7.9 dB | −10.5 dB | −17.4 dB | −19.7 dB | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/off-stop-probe/output.wav) |
| 長で停止 → Segment2 | 330.7 Hz | −8.0 dB | −10.6 dB | −17.5 dB | −19.8 dB | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/long-stop-probe/output.wav) |
| オフで停止 → Segment1 | 261.5 Hz | 0.0 dB | −0.1 dB | −5.3 dB | −15.9 dB | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/off-stop-restart/output.wav) |
| 長で停止 → Segment1 | 261.5 Hz | −0.1 dB | −0.1 dB | −6.4 dB | −15.6 dB | [WAV](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audio/long-stop-restart/output.wav) |

別 Segment を先頭から再生した場合、Reset オフ・長の2録音が近い音高・減衰になった。直接 Transition 時の Ocarina の持続に比べ、レベルは区間内に下降した。同じ Segment1 を選んで先頭から再生する経路では、Reset 設定にかかわらず最初の持続音が約261.5 Hz、基準と0.1 dB以内で始まり、その後に両曲線の効果が出た。この Segment1 は先頭に Band0 と中立の Step がある。別の AudioPath や中立 Step を省いた同一 Segment の再生に結果を適用するには追試が必要。

![曲線を通過後に Stop Immediate。赤い線が停止位置に残る](figures/seg-cc-audio-27-stop-position.jpg)
![Segment2 を選んだ後。左上のコンボは Segment2、子エディターは Segment1](figures/seg-cc-audio-28-probe-selected-after-stop.jpg)
![停止後に別 Segment を先頭から再生した試行](figures/seg-cc-audio-29-probe-separate-playback.jpg)
![Segment1 を再び先頭から再生。位置線は曲線の手前](figures/seg-cc-audio-30-same-segment-restart.jpg)

## Reset のチェックを切り替えた保存と再読込

長い設定の Expression をクリックし、F11 で **11 Expression Controller Curve Properties** を開く。Reset タブで **Enable Reset** をオフにすると、Reset Value と Bar・Beat・Grid・Tick の欄が灰色になり、横線で埋まる。スピンも無効。曲線の選択枠と形状は残る。Properties を閉じて Ctrl+S。保存済みの曲線を再び開き、オンにして保存した。

| 状態 | Reset Value 表示 | Reset Duration 表示 | 保存フラグ | 保存値 | 保存長（クロック） |
| --- | --- | --- | ---: | ---: | ---: |
| [変更前](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/inputs/both-long/Project2/Segment1.sgp) | 96 | 2・2・0・0 | 1 | 96 | 7,680 |
| [オフで保存](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/saved/expression-reset-disabled.sgp) | 横線 | 横線 | 0 | 0 | 0 |
| [オンに戻して保存](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/saved/expression-reset-reenabled.sgp) | 0 | 4・0・0・0 | 1 | 0 | 12,288 |

オンに戻した時点で Reset Value は0、Reset Duration は4小節。Project を閉じ、同じ保存を開き直して0と4小節を確認した。Pitch Bend の Reset 値、2曲線の Start Time・Duration・Start Value・End Value とノートレコードを比較した。Expression の再有効化による Reset Value 0 で実際に切り替える録音は未実施。

![オフにする前の Expression。Reset Value 96、2小節2拍](figures/seg-cc-audio-31-enabled-before.jpg)
![オフにすると値とスピンが灰色。欄に横線を表示](figures/seg-cc-audio-32-disabled-fields.jpg)
![Ctrl+S の後に同じ曲線を F11。Reset はオフで値が無効](figures/seg-cc-audio-33-disabled-after-save.jpg)
![再びオン。Reset Value は0、Duration は4小節](figures/seg-cc-audio-34-reenabled-fields.jpg)
![Project を閉じてから開き直した保存。同じ0と4小節](figures/seg-cc-audio-35-reenabled-reopened.jpg)

## 録音・画像・試聴環境の確認

録音19本は Windows の既定再生エンドポイントを48 kHz・32-bit float・ステレオでループバックした。左右の平均波形から RMS と自己相関の周期を計算。音量は録音サンプルの相対値。各ファイルの最初のパケットに discontinuity フラグが1件あり、いずれも初音の前だった。測定窓と WAV の範囲、入力のハッシュ、保存した2状態、撮影原本と掲載画像のバイト一致を照合した。原版が更新した6件の作業用 Project2.pro のハッシュも記録した。 [測定コード](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/measure.py) · [実行記録](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/run.json) · [撮影原本との対応表](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/published-figures.json) · [照合コード](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/audit.py)

Transition Options を **Use Segment’s Default**（灰色の境界は Barline）に戻し、Alternate Tempo 表示を初期の x50% に戻した。Project を閉じ、View の4項目を確認した。原版コピー1プロセスで待機。別の試行で有限ループの折り返しと、明示的な終端 Reset 曲線の位置による発音を比較した。直接切替で Reset のちょうどの境界に当たる場合と、押下中のポインター変化は追試に残る。 [ループ折り返しと Reset](seg-08-cc-loop-reset.md) [終了時のウィンドウ一覧](../../../work/original-gui/SEG-08-cc-playback-reset/20261115T073834528Z/captures/final-windows.json)

![Transition Options を初期の選択に戻した状態](figures/seg-cc-audio-36-restored-transition.jpg)
![View の4項目だけにチェック](figures/seg-cc-audio-37-view-restored.jpg)
![Project を閉じた原版コピー。Alternate Tempo は x50% に復元](figures/seg-cc-audio-38-idle.jpg)

