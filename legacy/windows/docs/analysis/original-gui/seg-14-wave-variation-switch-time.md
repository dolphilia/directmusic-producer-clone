# SEG-14 Wave Track の Variation 途中切替と第5小節の発音境界

2026-11-16。DirectMusic Producer 5.3.0.900 の原版コピーで、Wave Part の再生中に **Variation 1** を外した。120 BPM、4/4、7小節を2周する前回と同じ Segment。第5小節に **SfxAlarm が出なかった試行**と**出た試行**のうち、最も近いクリックを挟む区間は、録音で合わせた再生開始から **6.871〜7.040 秒**。第5小節の発音予定位置の **約1.21〜1.38秒前**に相当する。20枚の画面と、比較に使った11本の録音を掲載する。 [前回の検証](seg-14-wave-live-variation-boundary.md) · [試験入力と実行ファイルのハッシュ](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/run.json)

## 操作と初期状態

1. View は **Project Tree、Standard Toolbar、Status Bar、Transport Controls**。Alternate Tempo を **x100%** とし、無音の **BGDawn** を先頭から再生して **120.00** を適用した。次に **Segment1.sgp** を開いた。
2. 上段は PChannel 1、レイヤー **a**。番号ボタン **1・2** を表示し、**Play From Start** をクリック。Variation の順序は **in order from first**、Repeat は **1**。1周は14秒。下段の PChannel 2 は Wave 項目が空。
3. 第5小節の発音予定位置は1周目の **8.250 秒**。試行ごとに時刻を変え、再生中に上段の **1** を1回左クリックした。親ウィンドウは1280 × 752 px、対象ボタンの中心は左上から概ね **(290, 169)**。再生は2周目まで自然終了させた。
4. 時刻を詰める7試行と最後の対照では、毎回 Project を同じ入力から開き直し、BGDawn の再生をやり直した。変更確認には **No All** を選び、Segment と Wave ファイルは開始時のハッシュに一致した。 [Segment1.sgp](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/inputs/FarmGameProject/Segment1.sgp) · [120 BPM の BGDawn.sgp](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/inputs/FarmGameProject/BGDawn.sgp) · [試験前後の照合](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/audit.json)

![BGDawn の無音再生終了。Tempo 120.00、x100%、Elapsed 2.002 秒](figures/wave-switch-prime.jpg)
![Segment1 を開き、上段の Variation 1・2 を表示。左右に7小節、上下に2つの Wave Part](figures/wave-switch-open.jpg)
![対照 C00 の1周目。上段の赤い1](figures/wave-switch-control-first.jpg)
![対照 C01 の2周目第5小節。Variation 1・2 を表示したまま](figures/wave-switch-control-second.jpg)

## 録音から求めた境界

**A** は SfxAlarm、**C** は SfxCow、**—** はその小節の発音予定位置で新たな音を検出しなかったことを示す。各周の列は **第3 → 第4 → 第5 → 第6小節**。第1・2小節は採用した全試行で A、C の順。待ち時間は **Play From Start の操作呼び出し直前**からの指定値。クリック区間は録音の第1小節の Alarm を基準に変換した値。W720 と W750 は連続再生から得た補足試行。 [時刻と波形の測定結果](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/measurements.json)

| 試行 | 指定待ち時間（秒） | 1を外したクリック区間（秒） | 1周目 第3〜6小節 | 2周目 第3〜6小節 | 1周目 第5小節の RMS | 録音 |
| --- | ---: | ---: | --- | --- | ---: | --- |
| C00 | — | — | A＋C ／ — ／ A ／ C | — ／ A＋C ／ C ／ A | 0.066505 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/C00/output.wav) |
| C01 | — | — | A＋C ／ — ／ A ／ C | — ／ A＋C ／ C ／ A | 0.066506 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/C01/output.wav) |
| M685 | 7.060 | 6.804〜6.937 | A＋C ／ — ／ — ／ A | — ／ A＋C ／ C ／ A | 0.000012 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/M685/output.wav) |
| M6911 | 7.115 | 6.862〜7.004 | A＋C ／ — ／ — ／ A | — ／ A＋C ／ C ／ A | 0.000011 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/M6911/output.wav) |
| M6922 | 7.135 | 6.871〜7.008 | A＋C ／ — ／ — ／ A | — ／ A＋C ／ C ／ A | 0.000011 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/M6922/output.wav) |
| M6921 | 7.135 | 6.895〜7.040 | A＋C ／ — ／ A ／ A | — ／ A＋C ／ C ／ A | 0.066516 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/M6921/output.wav) |
| M696 | 7.170 | 6.923〜7.074 | A＋C ／ — ／ A ／ A | — ／ A＋C ／ C ／ A | 0.066507 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/M696/output.wav) |
| M706 | 7.275 | 7.012〜7.146 | A＋C ／ — ／ A ／ A | — ／ A＋C ／ C ／ A | 0.066508 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/M706/output.wav) |
| M717 | 7.380 | 7.130〜7.268 | A＋C ／ — ／ A ／ A | — ／ A＋C ／ C ／ A | 0.066500 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/M717/output.wav) |
| W720 | 7.410 | 7.165〜7.284 | A＋C ／ — ／ A ／ A | — ／ A＋C ／ C ／ A | 0.066510 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/W720/output.wav) |
| W750 | 7.710 | 7.423〜7.558 | A＋C ／ — ／ A ／ A | — ／ A＋C ／ C ／ A | 0.066509 | [WAV](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/W750/output.wav) |

- **M6922** のクリック区間は **6.871〜7.008秒**。第5小節の発音は検出せず、同じ周の第6小節は Alarm。
- **M6921** は同じ待ち時間でクリック区間 **6.896〜7.040秒**。第5・6小節とも Alarm。第5小節の Alarm に対する当てはめ倍率は **0.987**。
- 早い側は M6922 のクリック呼び出し直前、遅い側は M6921 の呼び出し直後を取ると、両方の操作を **約170 ms** の範囲に収められる。2つのクリック区間は重なる。Producer が入力を処理した瞬間や音声の準備が確定した時刻は、この撮影・録音では分からない。
- 2周目は切替の有無にかかわらず **第3小節は発音なし、第4小節は Alarm と Cow、第5小節は Cow、第6小節は Alarm**。第1小節の基準音は1周目から約14.000秒後。

## 画面の切り替わり

クリック前は上段の **1** が赤く、両 Variation の波形が見える。**1** を外すと上段が淡い黄色になり、第3小節の波形が消える。第1・2小節の共通波形は残る。第4小節に Cow、第5小節に Cow、第6小節に Alarm の波形が見える。画面の青い光と大きな黒い矢印は操作ツールの表示。

M685 と M696 は、第5小節の表示が両方とも **SfxCow**。録音の第5小節は M685 が発音検出なし、M696 が **SfxAlarm**。2つの画面は同じ Variation の表示に切り替わっており、録音の第5小節では Cow を検出しなかった。

![M685 のクリック後。上段の2が赤く、第3小節の波形が消え、第5小節に Cow](figures/wave-switch-early-click.jpg)
![M685 の1周目第5小節。表示は Cow、録音で新たな発音を検出せず](figures/wave-switch-early-bar5.jpg)
![M696 の1周目第5小節。同じ Cow の表示で、録音では Alarm](figures/wave-switch-late-bar5.jpg)

M6922 の最初のクリック後の画面では、第3小節はすでに空き、上段の **2** は黒く見えた。第5小節を通る画面で **2** は赤い。M6921 の最初のクリック後の撮影では、すでに **2** が赤い。Status Bar の **Elapsed** は各撮影時の表示。クリック呼び出し前後の値とは別に記録した。

![M6921 のクリック前。上段の赤い1と第3小節の波形](figures/wave-switch-repeat-before.jpg)
![M6921 のクリック後の撮影。上段の赤い2と第5小節の Cow。画面 Elapsed 8.250 秒](figures/wave-switch-repeat-alarm-click.jpg)
![M6921 の第5小節を通過中。録音では Alarm](figures/wave-switch-repeat-alarm-bar5.jpg)
![M6922 のクリック後の撮影。第3小節が空き、上段の2はまだ黒く見える。画面 Elapsed 7.095 秒](figures/wave-switch-repeat-silent-click.jpg)
![M6922 の第5小節を通過中。上段の2は赤く、録音で新たな発音を検出せず](figures/wave-switch-repeat-silent-bar5.jpg)
![M6921 の1周目第6小節。切替ありの全採用試行で Alarm を検出](figures/wave-switch-bar6.jpg)
![M6921 の2周目。Elapsed 約14.8秒、Offset は1秒未満](figures/wave-switch-second.jpg)
![M6922 の自然終了。Elapsed 28.004 秒、Offset 0](figures/wave-switch-ended.jpg)

## 連続再生時の基準音

Project を開き直さずに続けた W690 は、Variation 1・2 が表示された1周目の画面で、上段に **赤い3**、空の下段に **赤い5** が出た。上段の第1・2小節で基準音を検出できず、切替境界の表から除いた。第1小節付近の RMS は **0.000010**（対照 C00 は **0.059654**）。W750 の赤い **13** は空の下段で、上段は赤い1。W720、W750 は両周の基準音で整列できた。この後の比較では Project の開き直しをそろえた。 [基準音が欠けた W690 の録音](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/W690/output.wav) · [採用と除外の照合](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/audit.json)

![連続再生 W690 の1周目。上段は赤い3、空の下段は赤い5](figures/wave-switch-missing-anchor.jpg)
![連続再生 W750 の1周目。上段は赤い1、空の下段は赤い13](figures/wave-switch-empty-part.jpg)
![同じ入力に戻すため Project を閉じ、変更確認で No All](figures/wave-switch-close.jpg)

## 測定方法と復帰

既定の Windows 出力を **48 kHz、32-bit float、ステレオ**で各32秒録音した。左右平均と元の WVP の波形を相関させ、1周目の第1小節の Alarm の開始から **0.250秒**引いた点を基準にした。クリック API 前後の時刻は録音器が記録した時刻に対応させた。各発音予定位置の **1.45秒間**を、同じ録音の第1・2小節を参照として Alarm と Cow の2成分に当てはめた。発音ありは倍率0.80超・1.12未満かつ正規化残差0.30未満。発音なしの判定には、同じ窓の RMS が0.003未満で、両成分の倍率の絶対値が0.01未満を用いた。境界の前後で第5小節の録音 RMS は約 **0.000011** と **0.066516**。録音の不連続は再生開始基準より前、タイムスタンプエラーは0件。 [録音測定コード](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/measure_switch.py) · [ハッシュと録音を確認するコード](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/audit_switch.py)

調査用コピーを閉じ、作業開始時のコピーを **1件**起動した。Project は閉じ、Alternate Tempo は **x50%**、View は調査用の4項目。 [画面の出典とハッシュ](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/published-figures.json) · [復帰時のプロセス](../../../work/original-gui/SEG-14-wave-variation-switch-time/20261116T002338431Z/captures/99-original-processes.json)

![元の原版コピーの View。調査用4項目にチェック](figures/wave-switch-view.jpg)
![元の原版コピー。Project を閉じた状態で x50%](figures/wave-switch-idle.jpg)
