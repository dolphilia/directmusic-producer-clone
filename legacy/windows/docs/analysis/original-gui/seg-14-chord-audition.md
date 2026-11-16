# SEG-14　Chord Inversion の候補別試聴

[調査計画](README.md) · [Chord Inversion の Legal? と音域](seg-14-chord-inversion-range.md) · [外部 Style のコード転回](seg-14-external-style-inversion.md) · [素材と出自](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/fixture.json)

2026-11-15。Windows 11 25H2（26200.9974、96 DPI）で DirectMusic Producer 5.3.0.900 を使用。全景1280×752 px、Chord Properties は391×200 px。青い光と太い黒矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。MIDI の書き出しに限って Wave/MIDI Export Toolbar を追加した。

## 別の作業コピーで外部 Style の再生を追試

前の Producer を通常終了し、プロセス0件を確認してから、別フォルダーに複製したアプリを1件起動した。実行ファイルの SHA-256 は前のコピーと一致。起動時は作業領域が空で、ダイアログは出なかった。前回の **Narrow** の入力を独立した Project2 に複製した。Segment2 は6小節、1/4・4グリッド、100 BPM、Style1 の Part は G4〜G6、Chord Level 3、Variation 1。対象コードは第3小節の **2BM7**。

条件は **Level 3 の全候補を許可** と **第3転回だけを禁止** の2つ。どちらも Play From Start で21音を採取した。前回の対応する MIDI とそれぞれ全バイト一致し、Note On／Off、音高、時刻、Velocity も一致した。第3転回を禁止した原版保存のマスクは **0x07F07F**。 [全候補を許可した MIDI](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/midi/M01-copy-narrow-all.mid) · [第3転回を禁止した MIDI](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/midi/M02-copy-narrow-third-off.mid) · [原版保存](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/saved/18-copy-third-off.sgp) · [照合](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/replay.json)

![前の Producer の終了前](figures/chord-audition-01-01-prior-copy-idle-0.jpg)

![別作業コピーの起動直後。作業領域は空](figures/chord-audition-02-02-audition-copy-launch-0.jpg)

![起動直後の View。4項目を表示](figures/chord-audition-03-03-copy-view-baseline-1.jpg)

![独立した Project2 のパスを指定](figures/chord-audition-04-04-copy-project-path-1.jpg)

![再現用 Segment2。1CM7、2BM7、Style1](figures/chord-audition-05-06-copy-segment-open-0.jpg)

![基準の書き出し用に Wave/MIDI Export Toolbar を追加](figures/chord-audition-06-08-copy-export-on-view-1.jpg)

![別コピーの全候補許可で再生](figures/chord-audition-07-m01-copy-narrow-all-b-0.jpg)

![第3転回を禁止したことを画面で確認](figures/chord-audition-08-16-third-disabled-replay-clean-1.jpg)

![第3転回を禁止した Segment2 の保存](figures/chord-audition-09-18-copy-third-off-file-menu-1.jpg)

![別コピーの第3転回禁止で再生](figures/chord-audition-10-m02-copy-narrow-third-off-b-0.jpg)

## 4候補の緑のボタン

1. Segment2 の第3小節 **2BM7** を選択し、**F11 > Chord Inversion**。Level 3 は上から2段目。**Next** は Properties 左上から (185, 126)。右側の鍵盤が、ルート位置、第1、第2、第3転回の順に切り替わる。
2. 現在の候補で緑の **Play** (364, 128) をクリックする。右鍵盤の左から右に並ぶ4音が、低い方から順に鳴った。試聴後も鍵盤の候補と Legal?、Segment の停止状態を維持した。
3. 同じ第3転回で **Legal?** (339, 130) を外し、同じ緑のボタンを押す。ボタンは緑のまま、音の順序も同じ。再び許可しても同じ4音だった。Level 2 の緑のボタン (364, 158) は、その行に表示されたルート位置を鳴らした。

![Segment2 から開いたモデルレス Chord Properties](figures/chord-audition-11-10-inversion-start-inversion-0.jpg)

![Level 3 のルート位置。Legal? オン](figures/chord-audition-12-a01-root-before-1.jpg)

![ルート位置の緑のボタンを押した直後](figures/chord-audition-13-a01-root-after-1.jpg)

![Next で第1転回](figures/chord-audition-14-a02-first-before-1.jpg)

![第1転回を試聴](figures/chord-audition-15-a02-first-after-1.jpg)

![Next で第2転回](figures/chord-audition-16-a03-second-before-1.jpg)

![第2転回を試聴](figures/chord-audition-17-a03-second-after-1.jpg)

![Next で第3転回](figures/chord-audition-18-a04-third-before-1.jpg)

![第3転回を試聴](figures/chord-audition-19-a04-third-after-1.jpg)

## 試聴音の測定

録音は Windows の既定出力の WASAPI ループバック。48,000 Hz・2チャンネル・32ビット浮動小数。周波数は音声のスペクトルから読み、平均律の MIDI キーに換算した。開始位置はクリック要求の時刻と録音の時刻を対応付けた。停止中の7試行では、クリック要求から音が出るまで約0.22〜0.27秒。音の立ち上がりから0.16、0.40、0.64、0.88秒後に、それぞれ100 msの窓を取り、最も強い周波数を比較した。 [周波数窓](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/pitch-windows.json) · [候補の画面照合](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/candidate-pixels.json)

| Level | 候補 | Legal? | MIDI キー換算 | 主な周波数（Hz） | 録音 |
| --- | --- | --- | --- | --- | --- |
| 3 | ルート位置 | オン | 59／63／66／70 | 246.9／310.8／369.9／466.2 | [WAV](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/a-candidates/A01-root.wav) |
| 3 | 第1転回 | オン | 63／66／70／71 | 310.9／369.9／466.1／493.1 | [WAV](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/a-candidates/A02-first.wav) |
| 3 | 第2転回 | オン | 66／70／71／75 | 369.3／466.5／492.8／622.1 | [WAV](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/a-candidates/A03-second.wav) |
| 3 | 第3転回 | オン | 70／71／75／78 | 466.6／493.2／622.4／739.5 | [WAV](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/a-candidates/A04-third.wav) |
| 3 | 第3転回 | オフ | 70／71／75／78 | 465.9／493.8／622.4／739.9 | [WAV](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/b-legal/B01-third-illegal.wav) |
| 3 | 第3転回 | オン | 70／71／75／78 | 466.7／493.1／622.4／739.7 | [WAV](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/b-legal/B02-third-legal.wav) |
| 2 | ルート位置 | オン | 59／63／66／70 | 246.6／310.7／370.4／465.8 | [WAV](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/b-legal/B03-level2-root.wav) |

![第3転回を禁止。緑の試聴ボタンを表示](figures/chord-audition-20-12-third-off-clean-1.jpg)

![禁止した第3転回を試聴](figures/chord-audition-21-b01-third-illegal-after-1.jpg)

![同じ第3転回を再許可](figures/chord-audition-22-14-third-reenabled-clean-1.jpg)

![許可した第3転回を試聴](figures/chord-audition-23-b02-third-legal-after-1.jpg)

![Level 2 の緑のボタンでルート位置を試聴](figures/chord-audition-24-b03-level2-root-after-1.jpg)

## Segment の再生中に試聴する

予備録音では、2回目の Play From Start の直後も緑の再生ボタンのままで、聞こえたのは試聴音だった。再試行では **Tempo Properties** で先頭の Tempo イベントを **25.00** に設定し、Tempo Modifier **x100%**。再生だけの対照と試聴を重ねる試行の両方で、停止ボタンと位置線を確認した。

2回目の再生開始から **4.153秒** 後に、第3転回の Legal? を外した状態で緑のボタンを押した。対照と同じ位置の音声を比較すると、Segment のキー **71** に試聴のキー **70** が重なり、その後の窓で **71、75、78** が順に最も強く出た。試聴直後も停止ボタンが表示され、位置線は x311 から x417 へ進んだ。試聴後のグリッド13、17、23でそれぞれ **78、71、70** を両録音で確認した。録音の有音部は再生開始要求から約14.82秒まで続いた。 [再生時の音声照合](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/transport-overlap.json) · [再生のみ](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/d-verified-transport/D01-segment-alone.wav) · [試聴を重ねた再生](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/d-verified-transport/D02-segment-for-preview.wav) · [試聴を押した前後](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audio/d-verified-transport/D03-illegal-preview-live.wav)

![予備試行の単独再生。停止ボタンと位置線](figures/chord-audition-25-c01-transport-alone-after-0.jpg)

![予備試行の2回目。先頭再生ボタンが緑のまま](figures/chord-audition-26-c02-transport-with-preview-after-0.jpg)

![Tempo Properties。先頭イベントの保存済み100 BPM](figures/chord-audition-27-29-tempo-properties-1.jpg)

![25.00 BPM を入力して確定](figures/chord-audition-28-30-tempo-event-25-1.jpg)

![25 BPM、禁止した第3転回を表示して準備](figures/chord-audition-29-33-ready-overlap-not-on-transport-0.jpg)

![再生だけの対照を開始](figures/chord-audition-30-d01-segment-alone-after-0.jpg)

![対照が自然終了。再び先頭再生できる](figures/chord-audition-31-35-before-overlap-safe-pointer-0.jpg)

![2回目の開始後。停止ボタンと x311 の位置線](figures/chord-audition-32-d02-segment-for-preview-after-0.jpg)

![試聴直後。停止ボタンを表示し、位置線は x417](figures/chord-audition-33-d03-illegal-preview-live-after-0.jpg)

![再生中に押した禁止状態の第3転回のボタン](figures/chord-audition-34-d03-illegal-preview-live-after-1.jpg)

![試聴を重ねた再生も自然終了](figures/chord-audition-35-36-with-preview-natural-end-0.jpg)

## 終了と再読込

比較用の一時的な25 BPM変更を **No All** で破棄し、同じ Project を開き直して **100.00** と保存したケースを確認した。終了時は別作業コピー1プロセス、Project は閉じ、View は調査用の4項目、Tempo Modifier は x50%。 [実行環境と出力](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/audit.json)

![一時変更の保存確認。No All を選択](figures/chord-audition-36-39-close-project-1.jpg)

![再読込した Segment2。100.00 BPM](figures/chord-audition-37-47-readback-tempo-open-0.jpg)

![調査終了時に表示した4項目](figures/chord-audition-38-42-final-view-1.jpg)

![Project を閉じた単一の Producer。x50%](figures/chord-audition-39-50-final-idle-restored-0.jpg)

画面 39 枚、原版保存1点、MIDI 2本、ループバック録音4本。元録音と各操作の時刻を保存した。録音開始付近で不連続フラグのあるパケットは各クリックの測定窓の外だった。 [画像の対応](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/published-figures.json) · [録音の記録](../../../work/original-gui/SEG-14-chord-audition/20261115T123014682930Z/preview-audio.json)
