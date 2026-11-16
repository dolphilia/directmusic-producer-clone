# SEG-14　Style Track Seed の再適用と入力範囲

[調査計画](README.md) · [前回の Seed Variations](seg-14-style-seed.md) · [凍結素材と起動条件](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/fixture.json) · [MIDI と保存値](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/measurements.json)

2026-11-16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900。画面はスクリーンキーボードの下で1166×352 px。太い矢印と青い光は操作ツールの表示。View の通常表示は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。MIDI を採る間だけ Wave/MIDI Export Toolbar を追加し、倍率は x100% に設定した。

## 保存済み Seed 1 と同値の OK

前回の **Enable オン・Seed 1** の保存版を出発点にした。Segment2 の先頭に固定コード **2CM**、Style1、Band1 を配置した8小節の素材。4/4、240 BPM、Repeat 0。Style1 の Pattern1 は1小節、PChannel 1、in random order、Lock ID None。第1・第3拍の2音で、キー48・60・72・84をそれぞれ Variation 1〜4として読む。比較用 Project ごとに同じ凍結素材をコピーした。 [Seed 1 の原版保存](../../../work/original-gui/SEG-14-style-seed/20261111T180835698272Z/captures/seed-one-Segment2.sgp) · [今回のコピー手順](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/prepare_seed_study.py)

1. Segment2 の **Styles 見出し**を選び **F11 > Seed Variations > Edit Seed...** を開く。Edit Variation Seed はモーダルで、入力値の全体が最初に選択される。
2. A は起動後の未操作、Cancel、同値の OK の順に再生。Project を閉じて同じパスを同じ起動中に再読込し、再び未操作と同値の OK を比較した。最後に Enable をオフ・オンした。
3. B は別起動して**最初の再生より前に**同値の OK を押した。続けて1の打ち直し、777に変更、1に戻す操作を比較した。
4. 音列は Transport が **Segment2.sgp: Segment2** の状態で **Play From Start** を押し、自然終了まで書き出した MIDI から読む。各回は16の Note On と対応する Note Off を確認。表は第1〜8小節の第1拍のキーを示す。

![Segment2。8小節のタイムライン、Styles は Style1](figures/seed-range-01-a-control-segment-0.jpg)

![Seed Variations タブ。Enable オン、2つのボタンは有効](figures/seed-range-02-a-cancel-seed-page-1.jpg)

![保存値1。開いたときは数字が選択された状態](figures/seed-range-03-a-cancel-value-before-2.jpg)

![Cancel 後に Properties を閉じ、Segment へ戻る](figures/seed-range-04-a-cancel-close-props-0.jpg)

![Segment2 を対象に MIDI の書き出し開始を待機](figures/seed-range-05-a-control-untouched-armed-0.jpg)

| 操作 | 第1〜8小節の MIDI キー | 前回の Seed 1 |
| --- | --- | --- |
| A・別起動、未操作 | [84・60・84・84・84・60・48・60](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/A-control-untouched.mid) | 音列が異なる |
| A・Edit Seed を開いて Cancel | [60・84・48・60・72・84・48・84](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/A-control-after-cancel.mid) | 音列が異なる |
| A・値1のまま OK | [48・84・60・72・60・84・84・72](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/A-control-after-same-ok.mid) | 音列が異なる |
| A・直後の再試聴 | [72・60・60・84・84・60・84・48](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/A-control-after-same-ok-again.mid) | 音列が異なる |
| A・同じ起動で Project を再読込、未操作 | [72・48・72・84・48・48・48・60](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/A-control-reload-untouched.mid) | 音列が異なる |
| A・再読込後に値1のまま OK | [60・48・84・48・72・84・84・60](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/A-control-reload-same-ok.mid) | 音列が異なる |
| A・Enable をオフ、オン | [72・84・84・60・72・60・48・84](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/A-control-enable-toggle.mid) | 全バイト一致 |
| B・別起動、最初の再生より前に値1のまま OK | [48・72・84・48・84・72・72・72](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/B-same-same-ok-first.mid) | 音列が異なる |
| B・直後の再試聴 | [84・84・60・72・60・48・60・72](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/B-same-same-ok-again.mid) | 音列が異なる |
| B・1をキーで打ち直し OK | [60・60・48・84・84・60・48・48](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/B-same-typed-one-ok.mid) | 音列が異なる |
| B・1から777に変更 | [48・72・48・72・84・48・84・84](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/B-same-changed-777.mid) | 音列が異なる |
| B・777から1に戻す | [72・84・84・60・72・60・48・84](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/B-same-changed-back-one.mid) | 全バイト一致 |

**値1のまま OK を押した試行と、1を打ち直して OK を押した試行では、いずれも前回の Seed 1 と異なる音列だった。** A の起動直後、Cancel 後、OK 後2回、同じ起動中の Project 再読込後はいずれも異なる音列だった。B でも最初の再生前に OK を押した後の2回と、1を打ち直した回で異なる音列を得た。

A で Enable をオフ・オンした後と、B で **777から1に戻した後**は、前回の Seed 1 の MIDI と全バイト一致した。B で777に変更した回も、前回の Seed 777 の MIDI と全バイト一致。A と B の保存ファイルの `psrd` はいずれも Seed 1、Enable 1。照合では、原版での保存時に変わったコード名の終端以降の余白を切り分けた。 [以前の Seed 1 の MIDI](../../../work/original-gui/SEG-14-style-seed/20261111T180835698272Z/captures/36-seed1-first.mid) · [以前の Seed 777 の MIDI](../../../work/original-gui/SEG-14-style-seed/20261111T180835698272Z/captures/46-seed777-first.mid)

再生中は位置線が右へ移動した。青い縦グリッドと重なったフレームでは、トラック上の線が緑に見え、トラック下の空白では赤かった。グリッドの間に来たフレームはトラック上でも赤かった。自然終了時は緑の再生ボタンと Offset 0秒に戻った。 [位置線と Transport の色の計測](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/transport-frames.json)

![保存値1のまま OK を押す直前](figures/seed-range-06-a-same-number-value-before-2.jpg)

![同じパスを再読込した直後の Segment2](figures/seed-range-07-a-reload-segment-ready-0.jpg)

![Enable をオフにし、編集と生成が無効](figures/seed-range-08-a-enable-toggle-enable-off-stable-1.jpg)

![Enable を戻すと Seed 1 が表示される](figures/seed-range-09-a-enable-toggle-after-toggle-value-before-2.jpg)

![別起動。最初の再生より前に値1で OK](figures/seed-range-10-b-first-same-value-before-2.jpg)

![1をキーで打ち直して OK を押す前](figures/seed-range-11-b-typed-one-entered-2.jpg)

![変更の対照。1から777に変える](figures/seed-range-12-b-changed-777-entered-2.jpg)

![777から1へ変更する](figures/seed-range-13-b-return-one-entered-2.jpg)

![A・別起動、未操作の再生中](figures/seed-range-14-a-control-untouched-middle-0.jpg)

![A・Edit Seed を開いて Cancelの再生中](figures/seed-range-15-a-control-after-cancel-middle-0.jpg)

![A・値1のまま OKの再生中](figures/seed-range-16-a-control-after-same-ok-middle-0.jpg)

![A・直後の再試聴の再生中](figures/seed-range-17-a-control-after-same-ok-again-middle-0.jpg)

![A・同じ起動で Project を再読込、未操作の再生中](figures/seed-range-18-a-control-reload-untouched-middle-0.jpg)

![A・再読込後に値1のまま OKの再生中](figures/seed-range-19-a-control-reload-same-ok-middle-0.jpg)

![A・Enable をオフ、オンの再生中](figures/seed-range-20-a-control-enable-toggle-middle-0.jpg)

![B・別起動、最初の再生より前に値1のまま OKの再生中](figures/seed-range-21-b-same-same-ok-first-middle-0.jpg)

![B・直後の再試聴の再生中](figures/seed-range-22-b-same-same-ok-again-middle-0.jpg)

![B・1をキーで打ち直し OKの再生中](figures/seed-range-23-b-same-typed-one-ok-middle-0.jpg)

![B・1から777に変更の再生中](figures/seed-range-24-b-same-changed-777-middle-0.jpg)

![B・777から1に戻すの再生中](figures/seed-range-25-b-same-changed-back-one-middle-0.jpg)

![自然終了後。再生ボタンと Offset 0秒](figures/seed-range-26-b-same-changed-back-one-end-0.jpg)

## 入力上限、警告と保存

D は別起動して同じ設定を開いた。各行は入力欄を選択して消去し、表の入力を押して OK を選んだあと、Edit Seed を開き直した結果。キー入力は1文字ずつ入力し、貼り付けはまとまった文字列を送った。開き直した画面を撮って Cancel で閉じ、Ctrl+S 後の Segment2.sgp を分けて保存した。Seed と Enable は RIFF の `psrd` の各32-bit 値を読み取った。

| 試行 | 入力方法 | 入力した文字列 | OK の直前 | 結果 | 次に開いた値 | 保存値 |
| --- | --- | --- | --- | --- | --- | --- |
| 01 | キー入力 | `2147483648` | `2147483648` | 確定 | `2147483648` | [2147483648](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-01-signed-over.sgp) |
| 02 | 貼り付け | `4294967294` | `4294967294` | 確定 | `4294967294` | [4294967294](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-02-max-minus-one.sgp) |
| 03 | キー入力 | `4294967296` | `4294967296` | 警告 | `4294967294` | [4294967294](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-03-over-max-keys.sgp) |
| 04 | キー入力 | `4294967295` | `4294967295` | 確定 | `4294967295` | [4294967295](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-04-max.sgp) |
| 05 | 貼り付け | `4294967296` | `4294967296` | 警告 | `4294967295` | [4294967295](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-05-over-max-paste.sgp) |
| 06 | キー入力 | `42949672950` | `4294967295` | 確定 | `4294967295` | [4294967295](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-06-eleven-keys.sgp) |
| 07 | 貼り付け | `42949672950` | `4294967295` | 確定 | `4294967295` | [4294967295](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-07-eleven-paste.sgp) |
| 08 | キー入力 | `-1` | `1` | 確定 | `1` | [1](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-08-minus-keys.sgp) |
| 09 | 貼り付け | `-1` | `-1` | 確定 | `4294967295` | [4294967295](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-09-minus-paste.sgp) |
| 10 | キー入力 | `0` | `0` | 警告 | `4294967295` | [4294967295](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-10-zero.sgp) |
| 11 | キー入力 | 空欄 | 空欄 | 警告 | `4294967295` | [4294967295](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-11-empty.sgp) |
| 12 | 貼り付け | `0000000001` | `0000000001` | 確定 | `1` | [1](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-12-leading-zeros.sgp) |
| 13 | 貼り付け | `-2` | `-2` | 確定 | `4294967294` | [4294967294](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-13-negative-two.sgp) |
| 14 | 貼り付け | `1abc` | `1abc` | 確定 | `1` | [1](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-14-suffix.sgp) |
| 15 | 貼り付け | `4294967295` | `4294967295` | 確定 | `4294967295` | [4294967295](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-15-final-max.sgp) |

**4294967295** を入力・確定して保存できた。2147483648 と4294967294も受理した。4294967296はキー入力と貼り付けの両方で数値全体が表示され、OK 後に警告。11桁の42949672950では、どちらの経路でも入力欄に先頭10桁が残り、その4294967295が保存された。

キーで **-1** を押した回は負号が入らず **1** が保存された。貼り付けた場合は `-1` と `-2` を表示し、確定後はそれぞれ4294967295と4294967294。`0000000001` と `1abc` の貼り付けは、確定後にどちらも **1** になった。

**0、空欄、4294967296** では、タイトル **STYLER~1** の警告に「Please enter a number greater than 0.」と表示された。警告の OK を押すと Edit Variation Seed に戻り、入力欄には試した文字列が残った。Cancel で戻って開き直すと、直前に確定していた値を表示した。貼り付けで4294967296を試した警告は、スクリーンキーボードと重なる位置に出たため、**Alt+Space > 移動** で下にずらしてから全体を撮影した。

![キー入力 `2147483648`。OK の直前](figures/seed-range-27-d-01-signed-over-entered-2.jpg)

![キー入力 `2147483648`。閉じた後に開き直した値](figures/seed-range-28-d-01-signed-over-reopen-value-before-2.jpg)

![貼り付け `4294967294`。OK の直前](figures/seed-range-29-d-02-max-minus-one-entered-2.jpg)

![貼り付け `4294967294`。閉じた後に開き直した値](figures/seed-range-30-d-02-max-minus-one-reopen-value-before-2.jpg)

![キー入力 `4294967296`。OK の直前](figures/seed-range-31-d-03-over-max-keys-entered-2.jpg)

![キー入力 `4294967296`。OK の後に出た警告](figures/seed-range-32-d-03-over-max-keys-outcome-3.jpg)

![キー入力 `4294967296`。警告を閉じた後の入力欄](figures/seed-range-33-d-03-over-max-keys-after-warning-2.jpg)

![キー入力 `4294967296`。閉じた後に開き直した値](figures/seed-range-34-d-03-over-max-keys-reopen-value-before-2.jpg)

![キー入力 `4294967295`。OK の直前](figures/seed-range-35-d-04-max-entered-2.jpg)

![キー入力 `4294967295`。閉じた後に開き直した値](figures/seed-range-36-d-04-max-reopen-value-before-2.jpg)

![貼り付け `4294967296`。OK の直前](figures/seed-range-37-d-05-over-max-paste-entered-2.jpg)

![貼り付け `4294967296`。OK の後に出た警告](figures/seed-range-38-d-05-over-max-paste-warning-clean-3.jpg)

![貼り付け `4294967296`。警告を閉じた後の入力欄](figures/seed-range-39-d-05-over-max-paste-after-warning-2.jpg)

![貼り付け `4294967296`。閉じた後に開き直した値](figures/seed-range-40-d-05-over-max-paste-reopen-value-before-2.jpg)

![キー入力 `42949672950`。OK の直前](figures/seed-range-41-d-06-eleven-keys-entered-2.jpg)

![キー入力 `42949672950`。閉じた後に開き直した値](figures/seed-range-42-d-06-eleven-keys-reopen-value-before-2.jpg)

![貼り付け `42949672950`。OK の直前](figures/seed-range-43-d-07-eleven-paste-entered-2.jpg)

![貼り付け `42949672950`。閉じた後に開き直した値](figures/seed-range-44-d-07-eleven-paste-reopen-value-before-2.jpg)

![キー入力 `-1`。OK の直前](figures/seed-range-45-d-08-minus-keys-entered-2.jpg)

![キー入力 `-1`。閉じた後に開き直した値](figures/seed-range-46-d-08-minus-keys-reopen-value-before-2.jpg)

![貼り付け `-1`。OK の直前](figures/seed-range-47-d-09-minus-paste-entered-2.jpg)

![貼り付け `-1`。閉じた後に開き直した値](figures/seed-range-48-d-09-minus-paste-reopen-value-before-2.jpg)

![キー入力 `0`。OK の直前](figures/seed-range-49-d-10-zero-entered-2.jpg)

![キー入力 `0`。OK の後に出た警告](figures/seed-range-50-d-10-zero-outcome-3.jpg)

![キー入力 `0`。警告を閉じた後の入力欄](figures/seed-range-51-d-10-zero-after-warning-2.jpg)

![キー入力 `0`。閉じた後に開き直した値](figures/seed-range-52-d-10-zero-reopen-value-before-2.jpg)

![キー入力 空欄。OK の直前](figures/seed-range-53-d-11-empty-entered-2.jpg)

![キー入力 空欄。OK の後に出た警告](figures/seed-range-54-d-11-empty-outcome-3.jpg)

![キー入力 空欄。警告を閉じた後の入力欄](figures/seed-range-55-d-11-empty-after-warning-2.jpg)

![キー入力 空欄。閉じた後に開き直した値](figures/seed-range-56-d-11-empty-reopen-value-before-2.jpg)

![貼り付け `0000000001`。OK の直前](figures/seed-range-57-d-12-leading-zeros-entered-2.jpg)

![貼り付け `0000000001`。閉じた後に開き直した値](figures/seed-range-58-d-12-leading-zeros-reopen-value-before-2.jpg)

![貼り付け `-2`。OK の直前](figures/seed-range-59-d-13-negative-two-entered-2.jpg)

![貼り付け `-2`。閉じた後に開き直した値](figures/seed-range-60-d-13-negative-two-reopen-value-before-2.jpg)

![貼り付け `1abc`。OK の直前](figures/seed-range-61-d-14-suffix-entered-2.jpg)

![貼り付け `1abc`。閉じた後に開き直した値](figures/seed-range-62-d-14-suffix-reopen-value-before-2.jpg)

![貼り付け `4294967295`。OK の直前](figures/seed-range-63-d-15-final-max-entered-2.jpg)

![貼り付け `4294967295`。閉じた後に開き直した値](figures/seed-range-64-d-15-final-max-reopen-value-before-2.jpg)

## 上限側の保存値を別起動で再読込

D で **1から4294967295に変更**して保存。続けて再生した2回は、第1〜8小節すべてキー48（Variation 1）で、MIDI は全バイト一致した。

E は別起動で、D が保存したファイルと同じハッシュの Segment2 を開いた。画面に **4294967295** が復元され、開いたままの試聴と同値の OK 後にはそれぞれ異なる音列が出た。その後に Enable をオフ・オンすると、D の上限値の MIDI と全バイト一致した。E で保存し直した `psrd` も4294967295、Enable 1。 [別起動で読み込んだファイル](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/captures/E-input.json) · [別起動前の保存](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/D-15-final-max.sgp) · [別起動後の保存](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/saved/E-max-reloaded.sgp)

| 操作 | 第1〜8小節の MIDI キー |
| --- | --- |
| D・4294967295 を変更で確定した後 | [48・48・48・48・48・48・48・48](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/D-range-max-first.mid) |
| D・直後の再試聴 | [48・48・48・48・48・48・48・48](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/D-range-max-again.mid) |
| E・別起動、保存値の未操作再生 | [84・84・84・48・72・84・48・72](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/E-reload-max-untouched.mid) |
| E・4294967295 のまま OK | [60・60・48・60・60・84・72・72](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/E-reload-max-same-ok.mid) |
| E・保存値のまま Enable をオフ、オン | [48・48・48・48・48・48・48・48](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/midi/E-reload-max-enable-toggle.mid) |

![別起動前に確認した上限値4294967295](figures/seed-range-65-d-15-final-max-reopen-value-before-2.jpg)

![同じ Project を別起動で開いた Segment2](figures/seed-range-66-e-reload-segment-ready-0.jpg)

![別起動後に復元された4294967295](figures/seed-range-67-e-max-same-value-before-2.jpg)

![上限値を保ったまま Enable をオフにした直後](figures/seed-range-68-e-max-toggle-enable-off-stable-1.jpg)

![Enable を戻して再び開いた4294967295](figures/seed-range-69-e-max-toggle-after-toggle-value-before-2.jpg)

![D・4294967295 を変更で確定した後の再生中](figures/seed-range-70-d-range-max-first-middle-0.jpg)

![D・直後の再試聴の再生中](figures/seed-range-71-d-range-max-again-middle-0.jpg)

![E・別起動、保存値の未操作再生の再生中](figures/seed-range-72-e-reload-max-untouched-middle-0.jpg)

![E・4294967295 のまま OKの再生中](figures/seed-range-73-e-reload-max-same-ok-middle-0.jpg)

![E・保存値のまま Enable をオフ、オンの再生中](figures/seed-range-74-e-reload-max-enable-toggle-middle-0.jpg)

## 終了時の状態

MIDI の書き出し用ツールバーを隠し、試験用コピーを通常終了した。開始時の原版コピーを1件開き直し、Project を閉じた状態、x50%、View の調査用4項目を確認した。元のウィンドウ位置と最大化に戻した。 [開始時の件数](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/captures/00-original-processes.json) · [終了時の件数](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/captures/99-original-processes.json) · [終了時の画面状態](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/captures/final-windows.json)

掲載画面 75 枚、MIDI 17 本、Segment 保存 18 点。 [画像とハッシュの一覧](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/published-figures.json) · [照合結果](../../../work/original-gui/SEG-14-style-seed-bounds/20261115T181231923Z/audit.json)

![終了時の View。調査用の4項目](figures/seed-range-75-97-final-view-1.jpg)
