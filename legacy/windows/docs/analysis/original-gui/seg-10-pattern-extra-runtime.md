# SEG-10・12・14 Pattern Part の追加小節と Runtime 保存

DirectMusic Producer 5.3.0.900 の作業コピーで、Segment 内蔵の Pattern Part を調べた。本体を6小節にした試料では、**本体終了後の第7小節相当の2音が、Quick Response と After Prepare の両方で鳴った**。同じ2音を本体内に含めた7小節版でも発音を確認した。以前の Sequence の試料では、自然終了時に末尾の追加小節の2音は検出されなかった。 [Sequence の再生比較](seg-10-extra-bar-playback.md) · [別 Segment からの Transition](seg-10-transition-pickup.md)

2026-11-12 に設計用試料と6小節版の録音を作り、2026-11-15 に同じ実行ファイルの別起動で保存結果を再表示し、Runtime 出力と7小節版の録音を採取した。掲載32枚。全体画像は1280×752 px。プロパティとダイアログの単独画像は原版のウィンドウ単位の取得。青い光と黒い矢印は操作ツールの表示。 [入力・実行ファイルのハッシュ](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/run.json) · [画像の取得元とハッシュ](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/published-figures.json)

## 試料と追加小節の表示

調査用 Project の `SegmentPattern.sgp` は、付属サンプル SSBird の Tempo・Time Sig・Chord・内蔵 Pattern の構成を引き継いだ。試料作成時に元の音符と曲線を空にし、既定の出力で鳴らせる GM Piano1 に差し替えた。100 BPM、1/4、1拍4グリッド、PChannel 11。本体は Segment・Pattern・Part とも6小節、Start Time は先頭、Repeat は0。1小節は768 clocks、0.600秒。 [試料の作成コード](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/prepare_fixture.py) · [編集前の Pattern](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/inputs/PatternExtra/SegmentPattern.sgp)

1. Segment エディターで Pattern の左ヘッダーを選び、F11 で **Pattern Track Properties** を表示する。**Part** タブの **Length** を押すと **Set Part Length** が開く。
2. **Measures** を6のまま、**Extension bars** を0から1にし、**Display pick-up bar** をオンにする。**OK** 後、Part タブで **Default Play Mode** を **Fixed** に変える。固定音高の5音で録音を識別するために、この試料で選んだ設定。
3. Pattern を展開すると、ルーラーの第1小節より前と第6小節より後に灰色の格子が出る。第1小節の開始線と鍵盤の間に、左の灰色範囲が入る。右の灰色格子は Pattern のピアノロールに現れ、ルーラーの小節番号は6で終わる。このとき Segment 側の **Length** を開いても、追加小節1、ピックアップありを表示した。

![Pattern Track Properties の Part タブ。PChannel 11、1/4、Length 6 Bar(s)。](figures/seg-pattern-extra-01-part-tab.jpg)

*図1 Pattern Track Properties の Part タブ。PChannel 11、1/4、Length 6 Bar(s)。*

![Set Part Length の初期値。Measures 6、Extension bars 0、Display pick-up bar はオフ。](figures/seg-pattern-extra-02-part-length-initial.jpg)

*図2 Set Part Length の初期値。Measures 6、Extension bars 0、Display pick-up bar はオフ。*

![前後に1小節ずつ表示する設定を入力。確定前は背後のルーラーが元の位置にある。](figures/seg-pattern-extra-03-part-length-extras.jpg)

*図3 前後に1小節ずつ表示する設定を入力。確定前は背後のルーラーが元の位置にある。*

![確定後の Part タブ。下端に Pickup 1 と Ext 1 Bars が見え、Default Play Mode は Fixed。](figures/seg-pattern-extra-04-fixed-mode.jpg)

*図4 確定後の Part タブ。下端に Pickup 1 と Ext 1 Bars が見え、Default Play Mode は Fixed。*

![Pattern を展開。Variation ボタンの下に白と淡黄色の本体があり、前後に灰色の格子が1小節ずつ続く。](figures/seg-pattern-extra-05-gray-bars.jpg)

*図5 Pattern を展開。Variation ボタンの下に白と淡黄色の本体があり、前後に灰色の格子が1小節ずつ続く。*

## 左右の灰色範囲で音符を入力する

Variation 1 を選び、ピアノロールを縦にスクロールして C6 付近を表示。空セルをクリックして **Insert** を押した。左の灰色範囲では、今回選んだ2か所に挿入された。右の灰色範囲では、クリックした位置まで赤い線が進み、2回とも **Insert** の結果は本体第1小節の同じ拍内位置に出た。検証した位置は右の第2・第4グリッド。Pattern 選択や色の基本は [Pattern Part と Variation](seg-14-pattern-part.md) を参照。

右への配置は挿入済みの音符を選んで F11 を押し、**Pattern Note Properties → Note(s) → Start Time → Bar** を1から7へ変更して Tab で確定した。Beat・Grid・Tick はそのまま。2音は右の灰色範囲へ移動した。選択中の音符は赤、他の音符は青。保存時の開始位置は下表のとおり。開始時計は1グリッド192 clocksとして `GridStart × 192 + TimeOffset` から求めた。 [移動前の .sgp](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/captures/32-pattern-notes-SegmentPattern.sgp) · [移動後の .sgp](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/captures/39-pattern-extra-quick-SegmentPattern.sgp)

| 位置 | MIDI | 保存 GridStart | 保存 TimeOffset | 開始 clocks | 先頭基準の秒 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 左の追加範囲 | 79 | 0 | −576 | −576 | −0.450 |
| 左の追加範囲 | 74 | 0 | −192 | −192 | −0.150 |
| 本体1:1:2:0 | 72 | 1 | 0 | 192 | 0.150 |
| 右の追加範囲7:1:2:0 | 68 | 23 | 384 | 4800 | 3.750 |
| 右の追加範囲7:1:4:0 | 65 | 23 | 768 | 5184 | 4.050 |

5音とも Duration 191 clocks、Velocity 100、Variation マスク1。右の2音は GUI の Bar 7 に現れ、ファイルには本体最後のグリッド23と正のオフセットで保存された。

![左の灰色範囲の前寄りに挿入した MIDI 79。](figures/seg-pattern-extra-06-first-pickup.jpg)

*図6 左の灰色範囲の前寄りに挿入した MIDI 79。*

![左の灰色範囲の右端寄りに挿入した MIDI 74。](figures/seg-pattern-extra-07-second-pickup.jpg)

*図7 左の灰色範囲の右端寄りに挿入した MIDI 74。*

![本体第1小節の第2グリッドに挿入した MIDI 72。](figures/seg-pattern-extra-08-body-note.jpg)

*図8 本体第1小節の第2グリッドに挿入した MIDI 72。*

![右の灰色範囲をクリックすると、赤い位置線が本体の右端を越える。](figures/seg-pattern-extra-09-tail-cursor.jpg)

*図9 右の灰色範囲をクリックすると、赤い位置線が本体の右端を越える。*

![Insert 後、右の位置線を保ったまま、選択された赤い音符が本体第1小節の第2グリッドに出る。](figures/seg-pattern-extra-10-insert-wrap-first.jpg)

*図10 Insert 後、右の位置線を保ったまま、選択された赤い音符が本体第1小節の第2グリッドに出る。*

![右の灰色範囲の後方でも、挿入された音符は本体第1小節の第4グリッドに出る。](figures/seg-pattern-extra-11-insert-wrap-second.jpg)

*図11 右の灰色範囲の後方でも、挿入された音符は本体第1小節の第4グリッドに出る。*

![挿入した F5 の Note Properties。Start Time の Bar は1。](figures/seg-pattern-extra-12-note-before-move.jpg)

*図12 挿入した F5 の Note Properties。Start Time の Bar は1。*

![Bar 7 を確定すると F5 が右の灰色範囲に移る。Start Time の Grid は4。](figures/seg-pattern-extra-13-f5-tail.jpg)

*図13 Bar 7 を確定すると F5 が右の灰色範囲に移る。Start Time の Grid は4。*

![Ab5 も Bar 7 に移動。Grid 2 の音符が赤く選択されている。](figures/seg-pattern-extra-14-ab5-tail.jpg)

*図14 Ab5 も Bar 7 に移動。Grid 2 の音符が赤く選択されている。*

![左2音、本体1音、右2音の配置。右の灰色範囲に小節番号はない。](figures/seg-pattern-extra-15-five-notes.jpg)

*図15 左2音、本体1音、右2音の配置。右の灰色範囲に小節番号はない。*

## Play From Start と自然終了

6小節版は **Segment Properties → Boundary** を **Immediate** とし、Timing を **Quick Response** と **After Prepare** で1回ずつ録音した。次に、After Prepare のまま **Segment → Length → Number Measures** を7へ増やした。これだけで Pattern と Part の保存長も各7小節に増えた。音符を編集し直す操作は不要で、5件の `note` レコードはバイト単位で一致した。Part の GUID は変わった。 [6小節・After Prepare](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/captures/47-pattern-extra-after-SegmentPattern.sgp) · [7小節の保存ファイル](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/captures/71-pattern-body-SegmentPattern.sgp)

全条件で Transport Controls の **Play From Start** を使い、停止ボタンを押さずに自然終了まで待った。作業コピーの出力を WASAPI loopback で 48 kHz・2チャンネル・32-bit float として録音した。下表は各音高の基本波を期待位置付近の60 ms窓で測った結果。時刻欄は保存位置を100 BPMで換算した値。末尾2音の録音上の発音間隔は3条件とも0.300秒で、本体位置の照合に使った。 [録音の解析コード](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/measure.py) · [周波数窓と WAV 上の時刻](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/audio-results.json)

| 録音した条件 | 79 / −0.450秒 | 74 / −0.150秒 | 72 / 0.150秒 | 68 / 3.750秒 | 65 / 4.050秒 | 終了後 Elapsed |
| --- | --- | --- | --- | --- | --- | --- |
| 6小節・Quick Response | 検出なし | 検出なし | 発音 | 発音 | 発音 | 3.613秒 |
| 6小節・After Prepare | 発音 | 発音 | 発音 | 発音 | 発音 | 3.603秒 |
| 7小節・After Prepare | 発音 | 発音 | 発音 | 発音 | 発音 | 4.204秒 |

6小節版では、録音上の末尾2音の開始が本体の公称終端3.600秒より後にある。Transport と Elapsed は本体の終了を表示していた。7小節版ではこの2音は本体4.200秒の内側にあり、画面に第7小節が出る。7小節版の操作時には Alternate Tempo ボタンに `x50%` が残っていたが、録音上の末尾2音の間隔と Elapsed は100 BPM相当だった。ボタンに表示される値と有効状態は独立する。 [Alternate Tempo の操作](ui-13-transport-options-live.md) · [Quick Response の WAV](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/audio/pattern-quick/output.wav) · [After Prepare の WAV](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/audio/pattern-after/output.wav) · [7小節版の WAV](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/audio/pattern-body/output.wav)

![Segment Properties の Boundary。Immediate と Quick Response を表示。](figures/seg-pattern-extra-16-quick-boundary.jpg)

*図16 Segment Properties の Boundary。Immediate と Quick Response を表示。*

![Quick Response で Play From Start を実行した直後。](figures/seg-pattern-extra-17-quick-playing.jpg)

*図17 Quick Response で Play From Start を実行した直後。*

![Quick Response の自然終了後。Transport が再生可能な状態に戻り、Elapsed は3.613秒。](figures/seg-pattern-extra-18-quick-finished.jpg)

*図18 Quick Response の自然終了後。Transport が再生可能な状態に戻り、Elapsed は3.613秒。*

![Timing を After Prepare に切り替えた直後。固定高さのプロパティ枠で下段のラジオ項目が欠ける。](figures/seg-pattern-extra-19-after-boundary.jpg)

*図19 Timing を After Prepare に切り替えた直後。固定高さのプロパティ枠で下段のラジオ項目が欠ける。*

![After Prepare の自然終了後。Elapsed は3.603秒。](figures/seg-pattern-extra-20-after-finished.jpg)

*図20 After Prepare の自然終了後。Elapsed は3.603秒。*

![Segment Length に本体6小節・3.600秒、Extension bars 1、Display pick-up bar オンと出る。](figures/seg-pattern-extra-21-segment-length-6.jpg)

*図21 Segment Length に本体6小節・3.600秒、Extension bars 1、Display pick-up bar オンと出る。*

![Number Measures を7へ増やすと、その欄の横が4.200秒に更新される。](figures/seg-pattern-extra-22-segment-length-7.jpg)

*図22 Number Measures を7へ増やすと、その欄の横が4.200秒に更新される。*

![7小節を確定した結果。右の2音の横位置を保ったまま第7小節の白い領域が付き、灰色範囲はその右へ移る。](figures/seg-pattern-extra-23-seventh-bar.jpg)

*図23 7小節を確定した結果。右の2音の横位置を保ったまま第7小節の白い領域が付き、灰色範囲はその右へ移る。*

![7小節版が自然終了した画面。Elapsed は4.204秒。](figures/seg-pattern-extra-24-body-finished.jpg)

*図24 7小節版が自然終了した画面。Elapsed は4.204秒。*

## Runtime Save As… と出力内容

1. 作業コピーを再起動し、Project Tree の `SegmentPattern.sgp` を開く。ファイル行を右クリックして **Runtime Save As…**。最初の保存ダイアログは **RuntimeFiles** を表示し、`SegmentPattern.sgt` が選択済みだった。
2. 調査フォルダー内の `runtime/PatternExtra.sgt` を入力して保存する。**Confirm Runtime Default Destination** が出たら **いいえ** を選ぶ。選んだパスに書き出され、以後も元の `RuntimeFiles` が既定先として確認画面に出た。
3. 比較用の `SeqControl.sgp` を開いて `SeqControl.sgt` を保存する。続いて7小節へ変更した Pattern を `PatternBody.sgt` に保存する。保存ダイアログは前回のディレクトリを表示し、確認画面は各ファイルの既定先を別途表示した。

| 出力 | 設計用 → Runtime サイズ | 本体と Boundary | 保存されたノート |
| --- | ---: | --- | --- |
| [PatternExtra.sgt](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/runtime/PatternExtra.sgt) | 1974 → 1402 バイト | 4608 clocks、`segh` の Resolution は `0x400` | MIDI 79、74、72、68、65 の `note` が一致 |
| [PatternBody.sgt](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/runtime/PatternBody.sgt) | 1978 → 1406 バイト | 5376 clocks、同じ `0x400` | 同じ5音が一致 |
| [SeqControl.sgt](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/runtime/SeqControl.sgt) | 1136 → 866 バイト | 12288 clocks、同じ `0x400` | `evtl` が一致。−960、768、3840、11136、12672、13440 clocks の全6音 |

3点とも元の `segh` 全体が一致し、設計用の `LIST sgdl` が出力から省かれた。Pattern は `ptnh` と `prth` に6または7小節を保ち、`prth` と `prfc` の内容もそれぞれ出力前後で一致した。設計用の `LIST ppnd`、`pptd`、`LIST pprl` は出力にない。Sequence の追加小節1・ピックアップ1を持つ `LIST psql / psqc` も出力にない。本体の範囲外にある音符は、いずれも符号付きオフセットを含めて保存された。 [Sequence の出力元](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/captures/63-sequence-runtime-input-SeqControl.sgp) · [ファイル比較コード](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/audit.py) · [ファイル比較結果](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/audit.json)

再開時の起動コマンドはウィンドウ取得がタイムアウトした。ウィンドウ一覧を取り直すと、同じコピーのメイン画面が1件あった。Project を再表示でき、試験後は閉じた。 [終了時のウィンドウ一覧](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/captures/85-final-windows.json) · [実行プロセスの照合](../../../work/original-gui/SEG-10-pattern-extra-runtime/20261112T104943609869Z/captures/86-final-process.json)

録音対象は Producer の設計用 Segment。外部の DirectMusic ホストでの `.sgt` の再生、独立した Style の Pattern、複数 Part、ループや Live Transition 中の Pattern の末尾音は今後の比較条件。

![別起動で再表示した6小節版。左右の灰色の範囲と5音が残る。](figures/seg-pattern-extra-25-pattern-reopened.jpg)

*図25 別起動で再表示した6小節版。左右の灰色の範囲と5音が残る。*

![Project Tree の SegmentPattern.sgp ファイル行のメニュー。Runtime Save As… が有効。](figures/seg-pattern-extra-26-runtime-menu.jpg)

*図26 Project Tree の SegmentPattern.sgp ファイル行のメニュー。Runtime Save As… が有効。*

![最初の Runtime Save As。初期フォルダーは RuntimeFiles、ファイル種類は Segment Files (*.sgt)。](figures/seg-pattern-extra-27-runtime-dialog.jpg)

*図27 最初の Runtime Save As。初期フォルダーは RuntimeFiles、ファイル種類は Segment Files (*.sgt)。*

![既定先の変更を確認するダイアログ。元と新しいパスを本文に表示する。](figures/seg-pattern-extra-28-runtime-destination.jpg)

*図28 既定先の変更を確認するダイアログ。元と新しいパスを本文に表示する。*

![Sequence の4小節版。左の灰色範囲に1音、本体に3音、右の灰色範囲に2音がある。](figures/seg-pattern-extra-29-sequence-source.jpg)

*図29 Sequence の4小節版。左の灰色範囲に1音、本体に3音、右の灰色範囲に2音がある。*

![次の保存で前回使った runtime フォルダーを開き、SeqControl.sgt が選択済み。](figures/seg-pattern-extra-30-sequence-runtime-dialog.jpg)

*図30 次の保存で前回使った runtime フォルダーを開き、SeqControl.sgt が選択済み。*

![同じフォルダーに PatternBody.sgt を入力。先に出力した2ファイルも一覧にある。](figures/seg-pattern-extra-31-body-runtime-dialog.jpg)

*図31 同じフォルダーに PatternBody.sgt を入力。先に出力した2ファイルも一覧にある。*

![Project を閉じた後の View。Project Tree、Standard Toolbar、Status Bar、Transport Controls にチェックがある。](figures/seg-pattern-extra-32-view-returned.jpg)

*図32 Project を閉じた後の View。Project Tree、Standard Toolbar、Status Bar、Transport Controls にチェックがある。*
