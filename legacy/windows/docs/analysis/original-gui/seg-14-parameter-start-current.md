# SEG-14 Parameter Control の Start From Current と曲線ごとの発音

2026-11-16、原版コピーで **FarmGameProject > SfxAlarm** の **Echo1-WetDryMix** を観測した。Wave Part と Echo1 の PChannel は11、埋め込み AudioPath の初期 WetDryMix は30、Feedback は0、左の遅延は300 ms、右は600 ms。**Use Clocktime** を有効にし、**Alternate Tempo** を **x100%** にして **Play From Start** を使った。比較用の曲線を持つ Project を条件ごとに作り、起動時に開いた。 [比較素材とファイルのハッシュ](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/fixture.json) · [前回の曲線編集と Echo の調査](seg-14-parameter-control-followup.md)

## 曲線を選び、Start From Current を切り替える

1. Segment 内の縦スクロールバーを下端まで動かすと、**Echo1-WetDryMix** 行が見える。青い曲線の塗りをクリックすると、塗りが赤に変わり、黒いハンドルと曲線を囲む枠が出る。
2. **F11** で Properties を開く。再起動直後に **Parameter Control Track Properties** が出た回では、ペインを開いたまま曲線の塗りを再度クリックすると **Echo1-WetDryMix Properties** に切り替わった。
3. **Curve(s)** タブの最下段に **Start From Current** がある。この環境で Properties は391 × 200 pxで、チェックボックスとラベルは上部だけが見えた。ペイン内の左上原点から約 **(38, 195)** のボックス上端を1回クリックして切り替えられた。フォーカスの記録には **Start From Current**、コントロール ID **268** が出た。
4. チェック後も **Start Value** は `0.000`、**End Value** は `90.000`、**Type** は **Linear** と表示された。アクセシビリティツリーでも両端の値欄は編集可能として列挙された。今回はチェック中に値欄へ入力する試験は行っていない。

![曲線をクリックすると赤くなり、枠とハンドルが出る](figures/param-current-01-selected-linear.jpg)

![Curve(s) の最下段。Start From Current の上端が見える](figures/param-current-02-curve-off.jpg)

![ボックスの上端をクリックした直後](figures/param-current-03-toggle.jpg)

![同じ位置をクリックしてオフに戻した状態](figures/param-current-04-off-again.jpg)

![再起動直後に F11 で開いたトラック全体の Properties](figures/param-current-05-track-properties.jpg)

![ペインを開いたまま曲線を再選択。下端に保存済みのチェックが見える](figures/param-current-06-reopened-checked.jpg)

### 保存と再読込

Properties を閉じ、**Ctrl+S** で保存した。WetDryMix の曲線レコード `prcc` は1件、開始401クロック、終了1928クロック、端点 **0 → 90**、Shape `2`。Properties では **0.261〜1.255秒**、Duration **0.994秒**。チェックの操作で曲線レコード末尾の32ビット値が変わった。 [オフに戻したときのフォーカス記録](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/captures/UI-03-off-settled-a11y.json) · [各保存ファイルの解析](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/parameter-current-audit.json)

| 操作後の保存 | 曲線のフラグ |
| --- | ---: |
| 初期のオフ | `0x0` |
| 上端のクリックと Space | `0x0` |
| 上端を1回クリック | `0x1` |
| 再度クリックしてオフに戻す | `0x0` |
| もう一度オンにする | `0x1` |
| Project と Producer を終了し、同じファイルを別プロセスで開いて再保存 | `0x1` |

### 単独の Linear でチェック前後を比較

**0 → 90** の Linear 1本で、チェックあり2テイク（うち1回は再起動後）、チェックなし2テイクを比較した。原音で整列した左右波形の差分 RMS を区間ごとに求めた。各条件内も波形を比較し、テイク間のばらつきを測った。 [チェックあり](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/audio/U-on-01/output.wav) · [チェックなし](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/audio/U-off-01/output.wav) · [再読込後のチェックあり](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/audio/R-on-01/output.wav)

| 比較 | 0.36〜0.52秒 | 0.64〜1.12秒 | 1.53〜1.95秒 |
| --- | ---: | ---: | ---: |
| オン対オフの差分 RMS 中央値 | 0.01070 | 0.00948 | 0.00634 |
| オン2テイクの差分 RMS | 0.01251 | 0.01088 | 0.00769 |
| オフ2テイクの差分 RMS | 0.00759 | 0.00793 | 0.00489 |

オン対オフの差は、同じ条件を繰り返した際のばらつきと同程度だった。1.53〜1.95秒の残響 RMS はオンで **0.03773〜0.03774**、オフで **0.03774**。新しく開いた AudioPath と単独曲線の条件では、フラグによる発音の差を判別できなかった。後続試験では先行値10と82でチェックを比較し、複数選択中の一括切り替えと Undo を照合した。 [先行値と複数選択](seg-14-parameter-curve-order.md)

## Linear と Sine を単独・同時に再生

| 開いた素材 | Sine | Linear | Parameter Control の保存値 `trkx` |
| --- | --- | --- | ---: |
| Linear のみ | なし | 401〜1928クロック、25 → 59 | `0x50` |
| Sine のみ | 0〜2173クロック、79 → 0 | なし | `0x50` |
| 2本 | 同上 | 同上 | `0x50` |
| 2本、入力レコードを逆順 | 同上 | 同上 | `0x50` |
| `trkx` だけオフにした2本 | 同上 | 同上 | `0x40` |
| 原版が保存したオフの2本 | 同上 | 同上 | `0x40` |

1本ずつの素材と逆順の素材は、元の WetDryMix の `prcc` から行を抜き出すか、並べ替えて作成した。Wave の元ファイル、埋め込み AudioPath、Segment の長さは同じ。原版が保存したオフ素材と、`trkx` だけオフにした素材を比べると、Wave の `wpcu` と Parameter Control の `spcu` に各1バイトの差がある。どちらも新しい Producer プロセスで開き、それぞれ2回再生した。 [入力と元のオフ素材の出自](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/fixture.json)

![Linear のみ。囲みの中で右上がりに描かれる](figures/param-current-07-linear-only.jpg)

![Sine のみ。開始時の高さからゆるやかに下がる](figures/param-current-08-sine-only.jpg)

![2本。共通区間の開始と終了を縦の破線で表示する](figures/param-current-09-overlap.jpg)

![レコードを逆順にした入力を開いても同じ位置に描かれる](figures/param-current-10-reversed-input.jpg)

![Play From Start の再生中。赤い位置線と Elapsed、Offset が進む](figures/param-current-11-playing.jpg)

![原版がオフで保存したファイルを再読込。曲線は表示される](figures/param-current-12-native-disabled.jpg)

### 遅延音の比較

録音は既定出力の WASAPI ループバック、48 kHz、32-bit 浮動小数点、ステレオ。原音の冒頭0.18秒で波形を整列し、各比較区間で、原音と指定時間だけ遅らせた原音に対する係数を最小二乗で求めた。下表は左チャンネルの遅延成分の係数と、音源終了後のステレオ残響 RMS。各条件2テイクの範囲を示す。録音17テイクのうち7秒間が無音だったチェックありの1テイクは除外し、再起動後の録音を比較に加えた。有効16テイクの相関は **0.981〜0.998**、再生直前の測定区間は無音で、録音ピークは **0.222** 未満。 [全テイクの時刻、係数と差分](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/parameter-current-audit.json) · [解析コード](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/measure_current.py)

| 開いた素材 | 0.36〜0.48秒 | 0.60〜0.76秒 | 1.27〜1.40秒 | 1.53〜1.95秒の残響 RMS |
| --- | ---: | ---: | ---: | ---: |
| Linear のみ | 0.123〜0.131 | 0.116〜0.125 | 0.195 | 0.02652 |
| Sine のみ | 0.313 | 0.267 | 0.111〜0.113 | 0.00506 |
| 2本 | 0.177〜0.192 | 0.117〜0.129 | 0.191〜0.200 | 0.02652 |
| 2本、入力レコードを逆順 | 0.176〜0.187 | 0.124〜0.132 | 0.197〜0.201 | 0.02652 |
| `trkx` だけオフにした2本 | 0.179〜0.183 | 0.130〜0.132 | 0.199〜0.201 | 0.02652〜0.02653 |
| 原版が保存したオフの2本 | 0.182〜0.186 | 0.128〜0.130 | 0.195〜0.200 | 0.02652 |

- **重なりの早い区間**では2本の録音が単独2条件の中間にあり、0.60〜0.76秒では後から始まる Linear 単独の遅延係数に近づいた。エディターで表示した Linear の終了時刻1.255秒を過ぎた1.27〜1.40秒と残響も Linear 単独に近かった。後続試験では同じ Use Clocktime オンの設定で、Curve の保存時刻をミリ秒として読んだ時刻に近い発音境界を観測した。この対応では Linear の終了保存値1928は1.928秒で、1.27〜1.40秒は Linear の発音区間内に当たる。開始・終了時刻が同じ2件は後続試験でレコード順と発音を照合した。 [Linear 単独](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/audio/B-linear-01/output.wav) · [Sine 単独](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/audio/C-sine-01/output.wav) · [2本](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/audio/D-both-01/output.wav) · [同時開始の曲線](seg-14-parameter-curve-order.md#開始終了時刻が同じ曲線の順序) · [発音境界の後続試験](seg-14-parameter-boundary-gestures.md)
- **入力を逆順にした2本**は、元の順序で開いた2本と差分 RMS が反復のばらつきと同程度だった。両方を Ctrl+S で保存すると、`prcc` は **Sine → Linear** の開始時刻順。ファイルの並びを変えるだけでは、この組み合わせの結果は変わらなかった。 [逆順で開いた録音](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/audio/E-reverse-01/output.wav) · [原版で再保存した曲線](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/saved/E-reverse-native.sgp)
- **Enable Play オフで保存し、再読込した2本**は、原版が保存したオフ素材でも新しいプロセスで開いた直後の録音がオンに近かった。前回は同じセッションで **Flags > Enable Play** をオフに切り替えたとき、1.27〜1.40秒の係数が **0.128〜0.131** に下がった。保存ファイルの `trkx` は両試行で `0x40`。オフへ切り替えた直後と、その保存ファイルから別プロセスを始めたときの観測を記録した。後続試験では同じプロセスで Project を開き直した場合も Flags がオンとなり、エディターだけを開き直した場合はオフを保持した。 [Flags と発音を照合した後続試験](seg-14-parameter-targets.md#enable-play-のチェックを観測し同じファイルで録音) [原版のオフ素材を再読込した録音](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/audio/F-native-off-01/output.wav) · [前回のその場での切り替え](seg-14-parameter-control-followup.md#echo1-の出力と-enable-play)

## 作業環境を戻す

録音中は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目を使用した。終了時に **Alternate Tempo を x50%** に戻し、先に使っていた原版コピーを **Project を閉じた状態で1件** 起動した。 [終了時のプロセス](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/captures/99-original-processes.json) · [採取した画像の対応とハッシュ](../../../work/original-gui/SEG-14-parameter-start-current/20261115T193113456Z/published-parameter-current-figures.json)

![View の4項目だけがオン](figures/param-current-13-final-view.jpg)

