# SEG-15 複数 Segment の再生と前面・Transport の切り替え

DirectMusic Producer 5.3.0.900 の原版コピーで、2つの Segment を開いて再生した。前面の子エディター、Transport の対象名とボタン、Timeline の位置線、Windows の既定出力を照合した。操作時の本体は 946 × 352 px。座標の原点は本体画像左上。青い光と黒い矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。Secondary の試験中は **Secondary Segment Toolbar** も表示した。 [既存の複数文書の調査](seg-15-multiple-documents.md) · [再生・停止と位置線](seg-11-transport-position.md)

## 1. 2文書を区別する入力

| 物理ファイルと論理名 | 原版の音名 | MIDI 番号 | 単独再生で検出した周波数 |
| --- | --- | ---: | ---: |
| Segment1.sgp / LowPulse | C5 | 60 | 261.75 Hz |
| Segment2.sgp / HighPulse | A5 | 69 | 439.83 Hz |

TransportStudy Project の両 Segment は 4/4、9小節、120 BPM。Sequence はともに PChannel 1。先頭を384クロックとし、以後768クロックごとに長さ550、Velocity 100 の同じ音高を置いた。再生倍率は **x100%**。左の再生ボタン **Play From Start** を使った。1拍は0.5秒、ノートの開始間隔も0.5秒。

両方の Segment を開き、Standard Toolbar の縦並べボタン `(204,66)` で左右に並べた。今回の順序は左が HighPulse、右が LowPulse。前面は青い子ウィンドウのタイトルバーで確認した。 [固定入力と音高・時刻](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/fixture.json) · [LowPulse 単独の録音](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/low-control/output.wav)

![左右に並べた2つのエディター。左に HighPulse、右に LowPulse](figures/seg-doc-playback-01-tiled.jpg)

![LowPulse 単独の再生。赤い停止ボタンと右側の位置線が見える](figures/seg-doc-playback-02-low-control.jpg)

## 2. 再生中に前面と Tree の選択を変える

1. 右の **LowPulse** のタイトルをクリックし、Transport の `Segment1.sgp: LowPulse` を確かめて左の再生ボタンを押す。LowPulse の位置線が進み、左・右の Transport ボタンは赤い停止表示になる。
2. 再生中に左の **HighPulse** の子ウィンドウのタイトル `(331,132)` をクリック。左の枠が青くなり、Transport は `Segment2.sgp: HighPulse` に変更される。赤い停止表示は続く。HighPulse は第1小節側、背面の LowPulse は位置線と横スクロールが進んだ。
3. Tree の **HighPulse** の論理行も単一選択した。Transport は HighPulse を表示し続け、同じ間に録音から検出したのは LowPulse の音高。HighPulse の周波数は検出窓のしきい値を下回った。
4. 左の赤い **Stop Immediate** をクリックすると、緑の再生ボタンへ戻った。HighPulse が前面だった時点でも、LowPulse の出力が止まった。直後の画面は HighPulse を表示し続け、LowPulse の位置線は停止時の小節に残った。 [前面切り替えとメイン停止の録音](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/switch-while-playing/output.wav) · [各操作の要求・応答時刻](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/switch-while-playing/actions.json)

![再生開始側。LowPulse が前面で、Transport も LowPulse](figures/seg-doc-playback-03-low-front-playing.jpg)

![HighPulse を前面にした直後。Transport は HighPulse、背面の LowPulse の位置線が進む](figures/seg-doc-playback-04-high-raised.jpg)

![Tree で HighPulse を選んだ後。背面の LowPulse の表示範囲はさらに右へ移る](figures/seg-doc-playback-05-high-tree-selected.jpg)

![HighPulse が前面のまま Stop Immediate を押した後。メインは緑の再生ボタンに戻る](figures/seg-doc-playback-06-main-stop-high-front.jpg)

## 3. エディターを閉じた Segment をメインの一覧から再生

HighPulse の子ウィンドウの × を押すと、LowPulse の編集面だけが表示される。Tree の HighPulse の論理行は残る。Transport の一覧 `(146,96)` を開くと、LowPulse と HighPulse が並ぶ。HighPulse を選ぶと、前面には LowPulse の編集面、Transport には HighPulse が表示される。

Play From Start では **HighPulse の439.83 Hz** を検出した。画面にある LowPulse の位置線と Status Bar は直前の停止位置の表示を保持した。右の赤い停止ボタン（縦棒が付く）を押すと緑に戻る。WAV の時間軸ではボタン操作の要求・応答区間が **3.874〜3.982秒**、HighPulse の最終検出窓の中心が **4.215秒**。この回では HighPulse のエディターを開かずに、一覧指定、再生、右ボタンでの停止を確認した。 [エディターを閉じた HighPulse の再生と停止](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/background-boundary/output.wav)

![HighPulse の子ウィンドウを閉じた後。Tree の HighPulse は残る](figures/seg-doc-playback-07-low-window-only.jpg)

![メイン Transport の対象一覧に、LowPulse と HighPulse](figures/seg-doc-playback-08-main-list.jpg)

![一覧から HighPulse を選択。画面に表示しているエディターは LowPulse のまま](figures/seg-doc-playback-09-high-target-low-editor.jpg)

![HighPulse の再生中。停止ボタンが赤くなり、画面上の LowPulse の位置線は停止位置を保持](figures/seg-doc-playback-10-hidden-high-playing.jpg)

![右の停止ボタンを押した後。HighPulse が選択されたまま再生ボタンに戻る](figures/seg-doc-playback-11-boundary-button.jpg)

![停止後も LowPulse の編集面を表示](figures/seg-doc-playback-12-background-stopped.jpg)

## 4. Primary と Secondary を同時に再生

**View → Secondary Segment Toolbar** をオンにすると、メイン Transport の下に1〜4の枠が増えた。1枠目のコンボ `(210,126)` で **Segment2.sgp: HighPulse**。メインの一覧では **Segment1.sgp: LowPulse** を選んだ。HighPulse のエディターは閉じた状態。

| 順序と停止操作 | 音声で照合した挙動 |
| --- | --- |
| メインで LowPulse を開始。続いて枠1の対象欄の右にある緑の再生ボタン `(231,126)` で HighPulse を開始 | LowPulse 単独の後、2つの周波数が同じ80 msの窓に入った。枠1は赤い停止表示となり、対象欄は灰色 |
| 両方とも再生中に、メインの左の **Stop Immediate** | 一度の操作で両音が止まり、メインと枠1が緑に戻った |
| 先に枠1だけで HighPulse を開始。後からメインで LowPulse を開始 | HighPulse だけの間はメインの再生ボタンは緑のまま。押すと LowPulse が加わり、両音が重なった |

同時再生中も、メインの対象名は LowPulse、枠1は HighPulse。確認した同時検出窓は、メイン停止へ進んだ回で46窓、Secondary を先に開始した回で81窓。窓は25 msごとに採るため、同時検出窓の数は、25 ms間隔の重複する測定窓を数えた値。 [両方を開始してメインで停止した録音](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/secondary-main-stop/output.wav) · [Secondary を先に開始した録音](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/secondary-first/output.wav)

![Secondary Segment Toolbar を表示。メインの下に4枠が並ぶ](figures/seg-doc-playback-13-secondary-visible.jpg)

![Secondary の枠1にも両 Segment が候補として並ぶ](figures/seg-doc-playback-14-slot-list.jpg)

![メインに LowPulse、枠1に HighPulse を割り当てた停止時の画面](figures/seg-doc-playback-15-assigned-main-and-slot.jpg)

![両音の再生中。メインと枠1の停止ボタンが赤い](figures/seg-doc-playback-16-both-playing.jpg)

![メインの Stop Immediate の後。両方のボタンが緑へ戻る](figures/seg-doc-playback-19-main-stop-both.jpg)

![枠1だけ再生中。メインの LowPulse の再生ボタンは緑](figures/seg-doc-playback-20-secondary-first.jpg)

![Secondary を先に鳴らし、メインの LowPulse を開始した後](figures/seg-doc-playback-21-primary-added.jpg)

## 5. 枠1だけを停止する操作と境界設定

枠1のボタンを右クリックすると、**Secondary Segment Audition Options**（448 × 240 px）が開く。試験の初期表示は **Segment’s Default**、Timing は **Quick Response**、Cut Off は **Cut Off (Regenerate 2ndary Segs)**。Performance Boundary のリストは **Immediate、Grid、Beat、Barline、Align to Beat、Align to Barline、Align to Segment、End of Segment、End of Segment Queue** を含む。HighPulse 自体の **Segment Properties → Boundary** は **Immediate** と表示された。枠の条件を変更した際も HighPulse の .sgp は入力と一致した。

| 枠1の Performance Boundary と試行 | 枠の停止ボタンを押した後 | 枠停止の要求〜応答、HighPulse の最終検出窓の中心 |
| --- | --- | --- |
| 最初の Segment’s Default | 枠1は赤い表示が続いた。HighPulse と LowPulse はメイン停止の直前まで両方検出された | 7.353〜7.480秒、10.940秒 |
| 枠に Immediate を指定 | 枠1は緑に戻り、HighPulse が止まった。LowPulse はメインを止めるまで継続 | 7.106〜7.211秒、7.490秒 |
| Segment’s Default を選び直して確定 | 枠1は緑に戻り、LowPulse だけが続いた | 7.109〜7.247秒、7.490秒 |
| Segment’s Default で最初と同じ待ち時間を設定し再試行 | 枠1は緑に戻り、LowPulse だけが続いた | 7.358〜7.480秒、7.765秒 |

時刻は各録音の先頭を原点とする。最後の再試行は最初と同じ操作間隔を指定し、HighPulse の最初の検出は最初の回の4.215秒に対して4.815秒だった。最初の1回で枠1の音が続いた条件は未特定。**Immediate** と **Segment’s Default** の両方で、枠1を止めて Primary の音を維持できた回を採取した。 [最初の枠停止の試行](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/secondary-slot-stop/output.wav) · [Immediate を指定した録音](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/secondary-immediate-option/output.wav) · [既定に戻した録音](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/secondary-default-repeat/output.wav) · [最初の操作間隔を指定した再試行](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audio/secondary-default-late/output.wav)

![最初の枠停止の試行。ポインター位置のツールチップに Stop](figures/seg-doc-playback-17-first-slot-stop.jpg)

![最初の枠停止を押した後の画面。枠1は赤い状態を維持](figures/seg-doc-playback-18-first-slot-still-playing.jpg)

![枠1の右クリックで開く Secondary Segment Audition Options](figures/seg-doc-playback-22-slot-options.jpg)

![枠の Performance Boundary の候補一覧](figures/seg-doc-playback-23-boundary-choices.jpg)

![HighPulse の Segment Properties では Boundary が Immediate](figures/seg-doc-playback-24-segment-boundary.jpg)

![枠へ Immediate を指定した試行。枠1は緑、メインは赤](figures/seg-doc-playback-25-explicit-immediate-stopped-slot.jpg)

![枠の設定を Segment’s Default に戻して確定](figures/seg-doc-playback-26-returned-to-default.jpg)

![既定に戻した再試行。枠を停止した後もメイン再生が続く](figures/seg-doc-playback-27-default-recheck-stopped-slot.jpg)

![最初の操作間隔を指定した再試行。枠1は緑に戻る](figures/seg-doc-playback-28-later-default-recheck.jpg)

## 録音と終了状態

- 既定の Windows 出力を **48 kHz、32 bit float、ステレオ**で9回採取。80 ms の窓を25 msごとに取り、各音高の基音付近の成分が単独再生時のピークの12%以上に達した窓を検出した。操作からの時刻は録音開始時のカウンターと UTC の記録で合わせた。メインと枠のクリック要求・応答、録音の窓の中心、画面の Elapsed はそれぞれの値を保持した。 [録音ごとの時刻と周波数](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/measurements.json) · [測定コード](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/measure_transport_playback.py)
- 検証 Project を閉じた後、LowPulse と HighPulse の両 .sgp は入力とバイト単位で一致した。Project ファイルには操作後の差があった。最後は元の原版コピー1件だけを最大化、Project を閉じて x50% と調査用4項目に戻した。 [保存ファイル・録音のハッシュ](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/audit.json) · [29枚の画像の出典と寸法](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/published-figures.json) · [終了時のプロセス](../../../work/original-gui/SEG-15-multi-document-playback/20261116T041143787Z/captures/99-original-processes.json)

![終了時の View。Project Tree、Standard Toolbar、Status Bar、Transport Controls のみオン](figures/seg-doc-playback-29-final-view.jpg)
