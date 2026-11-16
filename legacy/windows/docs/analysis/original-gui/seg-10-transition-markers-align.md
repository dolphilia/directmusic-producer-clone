# SEG-10・12 直接 Transition の Marker と Align

2026-11-15。DirectMusic Producer 5.3.0.900 の作業コピーで、Transport の直接 Transition を9回録音した。**Transition at next marker** は切替元の上段 Marker を使い、通過後は指定の Beat に従った。**Align to Barline** は切替先の下段 Enter から発音し、代替境界を **on any Beat** と **on any Barline** で変えても、同じ音から始まった。 [Boundary・Timing とピックアップの比較](seg-10-transition-pickup.md) · [Segment Trigger での Align](seg-14-trigger-alignment.md)

掲載29枚。ウィンドウ全体は1280×752 px。プロパティやダイアログの単独画像は原版のウィンドウ単位の取得。青い光と黒い矢印は操作ツールの表示。 [試料・実行ファイルのハッシュ](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/run.json) · [画像の取得元とハッシュ](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/published-figures.json)

## 3つの Segment と Marker の上下段

すべて4/4、1拍768 clocks、1グリッド192 clocks、Start Time は先頭、Repeat は0。A-Primary は8小節で、PChannel 1 の Organ 1 の MIDI 50 が先頭から13824 clocks 続く。B-Plain と C-Enter は4小節で、PChannel 3 の Piano 1 に同じ18音を入れた。音高を時刻ごとに変えているため、録音から切替先のどの位置が聞こえ始めたかを特定できる。 [試料作成コード](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/prepare_fixture.py)

今回の3ファイルには Tempo Track がない。前の 100 BPM の試料から引き継いだ起動中の原版を使い、0.5拍ごとの識別音が録音上0.300秒間隔だったため、100 BPM相当として換算した。新しい Producer で同条件を作るときは、先に明示的な100 BPMの Tempo Track を再生し、倍率と発音間隔を照合する。 [Tempo Track を持たない Segment の起動直後と連続再生](seg-14-wave-tempo-restart.md)

| 文書 | Marker トラックの上段・青 | 下段・緑 |
| --- | --- | --- |
| A-Primary | Marker、3:2:2:0、7104 clocks、A の先頭から5.550秒 | Enter Switch Point、2:3:4:0、5184 clocks、A の先頭から4.050秒 |
| B-Plain | Marker、1:3:3:0、1920 clocks、B の先頭から1.500秒 | 空欄 |
| C-Enter | B と同じ Marker | Enter Switch Point、1:4:2:0、2496 clocks、C の先頭から1.950秒 |

Marker の小矩形を選ぶと選択対象が赤くなり、すでに **Marker/Enter Switch Point Properties** を開いていれば同じ枠内の Type と時刻が更新される。上段の保存チャンクは `play`、下段は `vals`。Properties の時刻は Measure、Beat、Grid、Tick の順。 [Marker トラックでの挿入と選択](seg-14-trigger-enter.md)

![A の Marker 行。下段の緑の Enter が先、上段の青い Marker が後にある。](figures/seg-transition-marker-01-source-layout.jpg)

*図1 A の Marker 行。下段の緑の Enter が先、上段の青い Marker が後にある。*

![A の上段を選択して F11。Properties の Type は Marker、位置は3:2:2:0。](figures/seg-transition-marker-02-source-marker.jpg)

*図2 A の上段を選択して F11。Properties の Type は Marker、位置は3:2:2:0。*

![A の下段をクリックすると、開いたままの Properties が Enter Switch Point、2:3:4:0 に切り替わる。](figures/seg-transition-marker-03-source-enter.jpg)

*図3 A の下段をクリックすると、開いたままの Properties が Enter Switch Point、2:3:4:0 に切り替わる。*

![B の Sequence と Marker 行。上段に青い Marker が1点ある。](figures/seg-transition-marker-04-destination-b.jpg)

*図4 B の Sequence と Marker 行。上段に青い Marker が1点ある。*

![C の同じ Sequence。Marker 行の下段に緑の Enter が加わる。](figures/seg-transition-marker-05-destination-c.jpg)

*図5 C の同じ Sequence。Marker 行の下段に緑の Enter が加わる。*

![C の下段の選択。Enter Switch Point は1:4:2:0。](figures/seg-transition-marker-06-destination-enter.jpg)

*図6 C の下段の選択。Enter Switch Point は1:4:2:0。*

![論理ノードの Segment Properties では、対応する欄の表記は Start at next marker。今回の素材ではオフ。](figures/seg-transition-marker-07-segment-properties-label.jpg)

*図7 論理ノードの Segment Properties では、対応する欄の表記は Start at next marker。今回の素材ではオフ。*

## Transport で切り替える

1. Project Tree から3つの Segment を開く。停止中の **Transition** ボタンを右クリックして **Transition Options** を開く。**Use Segment’s Default** をオフにし、試す境界を選ぶ。**Quick Response**、**Cut Off (Regenerate 2ndary Segs)**。**Transition Segment** と **Transition Pattern** はどちらも **None**。
2. A の子エディターを前面にし、**Play From Start**。B または C の論理ノードを1回クリックすると、Transport のコンボが切り替わる。A の子エディターはそのまま表示される。
3. **Transition** を左クリックする。A の位置線が切替付近まで進み、切替後も A のエディターを表示し続ける。録音後は **Stop Immediate** で停止する。

ダイアログの **Transition at next marker** をオンにすると **If no markers, transition:** と表示され、その下で既定値または明示した Boundary を選べる。同じ再生位置から C への切替を要求した **Beat** の比較では、オフで3.000秒、オンで5.550秒に C の先頭音が鳴った。A の下段 Enter の4.050秒を通過し、A の上段 Marker に合った。上段 Marker 通過後の5.694秒付近に要求すると、次の Beat の6.000秒付近で C の先頭音が鳴った。C の上段 Marker と下段 Enter は、これらの Beat 条件で C の発音開始位置を変えなかった。 [同梱ヘルプの Transition Options: Performance Boundary](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/transitionoptionsperformanceboundary.htm)

![停止中に Transition を右クリック。初期状態は Use Segment’s Default がオン。](figures/seg-transition-marker-08-options-default.jpg)

*図8 停止中に Transition を右クリック。初期状態は Use Segment’s Default がオン。*

![Use Segment’s Default をオフにして開いた Boundary の一覧。Align の3方式も表示される。](figures/seg-transition-marker-09-boundary-list.jpg)

*図9 Use Segment’s Default をオフにして開いた Boundary の一覧。Align の3方式も表示される。*

![A の Play From Start。左端の再生ボタンが停止表示に切り替わる。](figures/seg-transition-marker-10-play-source.jpg)

*図10 A の Play From Start。左端の再生ボタンが停止表示に切り替わる。*

![C の論理ノードを1回クリック。Transport の選択先だけが C になり、エディターは A を表示。](figures/seg-transition-marker-11-transport-target.jpg)

*図11 C の論理ノードを1回クリック。Transport の選択先だけが C になり、エディターは A を表示。*

![マーカー指定オフの Beat。A の線は第2小節の途中に残る。](figures/seg-transition-marker-12-beat-before-marker.jpg)

*図12 マーカー指定オフの Beat。A の線は第2小節の途中に残る。*

![Transition at next marker がオンのとき、If no markers, transition: がチェック欄と既定値の間に出る。](figures/seg-transition-marker-13-next-marker.jpg)

*図13 Transition at next marker がオンのとき、If no markers, transition: がチェック欄と既定値の間に出る。*

![切替要求後、まだ上段 Marker へ達していない時点。A の画面と進行位置が見える。](figures/seg-transition-marker-14-wait-marker.jpg)

*図14 切替要求後、まだ上段 Marker へ達していない時点。A の画面と進行位置が見える。*

![切替後、A の赤い線は上段の青い Marker 付近に残った。](figures/seg-transition-marker-15-reached-marker.jpg)

*図15 切替後、A の赤い線は上段の青い Marker 付近に残った。*

![上段 Marker を過ぎて切替を要求した回。A の線は青い Marker より右に残った。](figures/seg-transition-marker-16-past-marker.jpg)

*図16 上段 Marker を過ぎて切替を要求した回。A の線は青い Marker より右に残った。*

## Align の起点と代替境界

**Align to Beat / Barline / Segment** を選ぶと **Align Options** の4択が有効になる。**at any Time**、**on any Grid**、**on any Beat**、**on any Barline**。**Transition at next marker**、**Transition Segment**、**Transition Pattern** は無効になる。Marker がオンの Beat から Align に変更したとき、Marker のチェックは消えた。Align の種類を変えたときは設定済みの代替境界が残った。

- **Align to Barline / on any Beat** で B に切り替えると、B の先頭は A 第2小節の先頭2.400秒付近に対応し、B の1拍目の音を飛ばして、2拍目の MIDI 68 から聞こえた。**on any Barline** では A の第3小節先頭4.800秒付近に B の先頭が来て、MIDI 60 から始まった。
- 同じ **Align to Barline** で C に切り替えると、代替境界の2条件とも、A の第2小節先頭に C の先頭が対応する。最初に聞こえたのは、C の下段 Enter に置いた MIDI 75。A から約4.355秒で、C の上段 Marker が対応する約3.900秒も通過した。
- 下段 Enter のない B に **on any Beat** で切り替えると、**Align to Beat** は約3.005秒に B の先頭から発音した。**Align to Segment** も最初の発音は約3.005秒で、B の先頭は A の先頭に対応しており、ローカル3840 clocksの MIDI 74 から聞こえた。発音時刻だけではこの2条件を区別できない。

[同梱ヘルプの Transition Options: Align Options](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/transitionoptionsalignoptions.htm)

![マーカー指定をオンにした状態から Align to Barline を選ぶと、同欄のチェックが消えて無効になり、Align Options が有効になる。](figures/seg-transition-marker-17-align-enabled.jpg)

*図17 マーカー指定をオンにした状態から Align to Barline を選ぶと、同欄のチェックが消えて無効になり、Align Options が有効になる。*

![Align to Barline と on any Beat を確定し、再表示。両方の選択が残っている。](figures/seg-transition-marker-18-fallback-beat.jpg)

*図18 Align to Barline と on any Beat を確定し、再表示。両方の選択が残っている。*

![Enter のない B。on any Beat で切り替えた後の A の画面。](figures/seg-transition-marker-19-b-beat.jpg)

*図19 Enter のない B。on any Beat で切り替えた後の A の画面。*

![Enter のある C。同じ設定でも、A の位置線は B の回より後ろに残る。](figures/seg-transition-marker-20-c-beat.jpg)

*図20 Enter のある C。同じ設定でも、A の位置線は B の回より後ろに残る。*

![代替境界を on any Barline に変更。](figures/seg-transition-marker-21-fallback-barline.jpg)

*図21 代替境界を on any Barline に変更。*

![B へ切り替えた後、A の線が第3小節の開始付近に残る。](figures/seg-transition-marker-22-b-barline.jpg)

*図22 B へ切り替えた後、A の線が第3小節の開始付近に残る。*

![C へ切り替えた後の位置は on any Beat のときと同じ。](figures/seg-transition-marker-23-c-barline.jpg)

*図23 C へ切り替えた後の位置は on any Beat のときと同じ。*

![Align to Beat と on any Beat。](figures/seg-transition-marker-24-align-to-beat.jpg)

*図24 Align to Beat と on any Beat。*

![Align to Segment に変更すると、on any Beat が保持される。](figures/seg-transition-marker-25-align-to-segment.jpg)

*図25 Align to Segment に変更すると、on any Beat が保持される。*

## 録音と保存データの照合

秒数は A の最初の発音を基準とした値。要求は UI 入力の直前の時刻で、個々の入力前後の区間は測定 JSON にある。切替先の起点は、複数の発音位置から保存上のローカル時刻を差し引いた推定値。Align ではこの起点より後の音から再生される条件がある。

| 切替先 | 設定 | 要求（秒） | 切替先の起点（秒） | 最初の発音（秒） | 切替先の clocks / MIDI | 検出音数 | 録音 |
| --- | --- | ---: | ---: | ---: | --- | ---: | --- |
| C | Beat・Marker オフ | 2.690 | 3.000 | 3.000 | 0 / 60 | 18 | [1](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/02-beat-off/output.wav) |
| C | Beat・Marker オン | 2.691 | 5.555 | 5.550 | 0 / 60 | 18 | [2](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/03-beat-marker/output.wav) |
| C | Beat・Marker オン、通過後 | 5.694 | 6.000 | 5.995 | 0 / 60 | 18 | [3](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/04-beat-marker-past/output.wav) |
| B | Align to Barline / on any Beat | 2.676 | 2.405 | 3.010 | 768 / 68 | 16 | [4](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/05-align-b-beat/output.wav) |
| C | Align to Barline / on any Beat | 2.689 | 2.405 | 4.355 | 2496 / 75 | 11 | [5](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/06-align-c-beat/output.wav) |
| B | Align to Barline / on any Barline | 2.663 | 4.805 | 4.800 | 0 / 60 | 18 | [6](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/07-align-b-bar/output.wav) |
| C | Align to Barline / on any Barline | 2.878 | 2.405 | 4.355 | 2496 / 75 | 11 | [7](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/08-align-c-bar/output.wav) |
| B | Align to Beat / on any Beat | 2.702 | 3.005 | 3.005 | 0 / 60 | 18 | [8](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/09-align-beat-b-beat/output.wav) |
| B | Align to Segment / on any Beat | 2.674 | 0.000 | 3.005 | 3840 / 74 | 7 | [9](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audio/10-align-segment-b-beat/output.wav) |

Windows の既定出力を WASAPI loopback で48 kHz・2チャンネル・32-bit float として記録した。60 ms の窓を5 ms刻みで移動し、MIDI 50 と各識別音の周波数成分を測定した。A の持続音の倍音が MIDI 74 の近くにあるため、要求前の基準振幅を使って立ち上がりを判定した。録音9本で、最初の識別音とそれ以降のすべての音を保存時刻と30 ms以内で照合した。タイムスタンプエラーは0。開始時の不連続フラグ各1件は発音前だった。 [測定コード](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/measure.py) · [測定結果](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/measurements.json) · [マーカー・ノート列・WAV の照合コード](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audit.py) · [照合結果](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/audit.json)

WASAPI の最初の起動試行は準備ファイルを作成できず、再生操作に入る前に終了した。録音ヘルパーを Windows の既定出力にアクセスできる実行環境で起動し直し、9条件の録音を採取した。今回の直接切替は、固定拍子と一定テンポの Sequence が対象。Align の **at any Time** と **on any Grid** の発音差、Pattern の Variation Enter を用いた直接切替、中間の Segment や Pattern を使う Transition は追試範囲。

## 終了時の異常終了と復旧

試験後は Transition Options の初期値を復元して停止し、**Window → Close All** を操作した。直後の最後の取得画面には C が残り、その次の取得時に原版のウィンドウが消えた。Windows の Application Error は、作業コピーと同じ PID に対して `KERNELBASE.dll` と例外 `0xe06d7363`、`0xc000041d` を記録した。再現操作は1回で、具体的な原因は未特定。調査用 `.sgp` 3点は凍結入力と一致し、録音を読み取れた。

Producer が0件であることを確認して同じ作業コピーを1件起動。Project を開いていない状態に戻り、View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目だった。 [終了イベント](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/captures/68-close-fault-event.json) · [復旧後のプロセス](../../../work/original-gui/SEG-10-transition-markers/20261115T014139032241Z/captures/73-final-process.json)

![終了前に Use Segment’s Default をオンに戻した。](figures/seg-transition-marker-26-settings-restored.jpg)

*図26 終了前に Use Segment’s Default をオンに戻した。*

![再生を停止して Window メニューを開いた状態。3件の子エディターが並ぶ。](figures/seg-transition-marker-27-before-close-all.jpg)

*図27 再生を停止して Window メニューを開いた状態。3件の子エディターが並ぶ。*

![再起動後の原版。Project Tree は空で、ダイアログは表示されていない。](figures/seg-transition-marker-28-after-recovery.jpg)

*図28 再起動後の原版。Project Tree は空で、ダイアログは表示されていない。*

![復旧後の View。指定の4項目がオン。](figures/seg-transition-marker-29-view-verified.jpg)

*図29 復旧後の View。指定の4項目がオン。*
