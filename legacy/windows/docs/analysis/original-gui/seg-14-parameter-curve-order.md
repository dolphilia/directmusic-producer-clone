# SEG-14 Parameter Control の先行値、複数選択と同時開始の曲線

2026-11-16。DirectMusic Producer 5.3.0.900 のコピーで、**FarmGameProject > SfxAlarm > Echo1-WetDryMix** を調べた。Wave と Echo1 は PChannel 11。埋め込み AudioPath の初期 WetDryMix は30、Feedback は0、遅延は左300 ms、右600 ms。比較素材は WetDryMix の曲線レコードだけを差し替えた。Wave、AudioPath、Segment の長さは同じ。画面の黒い矢印と青い光は操作ツールの表示。 [素材とファイルハッシュ](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/fixture.json) · [対象探索と Enable Play の再読込](seg-14-parameter-targets.md)

## 2本の Start From Current が混在する場合

左の曲線は **20 → 60**、チェックなし。右は **65 → 35**、チェックあり。どちらも **Linear**。曲線を1本ずつクリックすると、選んだ曲線だけが赤くなり、Properties の開始・終了値とチェックがその曲線に切り替わった。 **Start From Current** は高さ200 pxのペインの下端にあり、この環境では上部だけが見える。

![2本を開いた直後。未選択の曲線は青](figures/param-order-01-unselected.jpg)

![左の曲線。20.000 → 60.000 でチェックなし](figures/param-order-02-first-off.jpg)

![右の曲線。65.000 → 35.000 でチェックあり](figures/param-order-03-second-on.jpg)

右側の曲線を選んだまま **Ctrl+A** を押すと、両方が赤くなり、それぞれに枠とハンドルが出た。この直後、開いていた Properties には右側の単独選択時の値とチェックが残った。**Flip Vertical** を押すと2本が同時に反転し、開始値・終了値と時刻の一部が破線になり、共通の Type は **Linear** のままだった。**Start From Current** の見えている上部には、混在を示すグレーの印が出た。もう一度 Flip Vertical を押すと端点は元に戻り、混在表示を保った。

![Ctrl+A 直後。曲線は両方赤く、ペインは右側の値を表示](figures/param-order-04-select-all.jpg)

![1回目の Flip Vertical 後。両方の曲線が反転し、値欄が破線になる](figures/param-order-05-flip-together.jpg)

![2回目の Flip Vertical 後。下端のチェック欄はグレーの混在表示](figures/param-order-06-mixed-check.jpg)

両方を選んだまま、ペイン左上から約 **(38, 195)** のチェック欄の上端をクリックした。1回目で両方がオフ、もう1回で両方がオン。チェック操作ごとに Standard Toolbar の保存ボタンで採取した。Properties を閉じ、同じストリップの曲線外をクリックして **Ctrl+Z** を2回実行した。1回目で両方オフ、2回目で元の混在に戻った。各保存で開始・終了時刻、端点と形状は一致した。 [5件の原版保存と選択状態の照合](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/curve-order-evidence.json)

| 保存した状態 | 左の曲線のフラグ | 右の曲線のフラグ |
| --- | ---: | ---: |
| 反転を2回行って値を戻した混在状態 | `0x0` | `0x1` |
| チェックを1回クリック | `0x0` | `0x0` |
| もう1回クリック | `0x1` | `0x1` |
| Undo 1回 | `0x0` | `0x0` |
| Undo 2回 | `0x0` | `0x1` |

![1回目のクリック後。複数選択のチェックが外れる](figures/param-order-07-all-off.jpg)

![2回目のクリック後。複数選択のチェックが入る](figures/param-order-08-all-on.jpg)

![Undo 2回後。曲線の形と時刻を保つ](figures/param-order-09-after-undo.jpg)

## 異なる先行値からの再生

同じ WetDryMix パラメーターに2本を配置した。先行曲線は **0〜600の保存値**（エディター換算で約0〜0.391秒）、値は **10** または **82** で一定。後続は **704〜1720の保存値**（エディター換算で約0.458〜1.120秒）の Linear、保存上の端点は **25 → 55**。後続のみ **Start From Current** をオフ・オンにした。いずれも Use Clocktime はオンで、Alternate Tempo は **x100%**。4条件を個別に開き直し、同じ **Play From Start** で録音した。原版の再保存では4条件とも上記の端点とフラグが保持された。 [8条件の入力レコードと全保存](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/curve-order-evidence.json)

![先行10、後続のチェックなし](figures/param-order-10-low-off.jpg)

![先行10、後続のチェックあり。タイムラインの形は同じ](figures/param-order-11-low-on.jpg)

![先行82、後続のチェックなし](figures/param-order-12-high-off.jpg)

![先行82、後続のチェックあり。先行曲線は開始位置の縦線](figures/param-order-13-high-on.jpg)

![先行82・チェックありを再生中。赤い再生位置線が進む](figures/param-order-14-playing.jpg)

録音は既定出力の WASAPI ループバック、48 kHz、32-bit 浮動小数点、ステレオ。原音の冒頭0.18秒で整列し、左チャンネルを原音と300 ms遅延成分の和として近似した。下表は遅延成分の係数。値の範囲は各条件2回。今回の比較全体で17回録音し、無音1回のため **先行82・オフ** を同じ凍結入力で別プロセスから録り直した。有効16回の相関は **0.978〜0.998**。 [各録音の時刻、差分と係数](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/curve-order-audio-audit.json) · [解析コード](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/measure_order.py)

| 先行値 | 後続のチェック | 0.325〜0.425秒 | 0.84〜1.05秒 | 1.20〜1.38秒 |
| ---: | --- | ---: | ---: | ---: |
| 10 | オフ | 0.046〜0.051 | 0.132〜0.136 | 0.181〜0.183 |
| 82 | オフ | 0.351〜0.355 | 0.136〜0.139 | 0.182〜0.186 |
| 10 | オン | 0.043〜0.061 | 0.078〜0.089 | 0.151〜0.157 |
| 82 | オン | 0.351〜0.360 | 0.318〜0.323 | 0.282〜0.291 |

後続のチェックがオフの2条件は、先行値の差があっても **0.84〜1.05秒** に近い係数へ移った。チェックをオンにすると、同じ区間の出力は先行値10で低く、82で高かった。先行値の違いが、保存上の端点 **25 → 55** を変えずに後続の発音へ現れた。先行曲線のない単独 Linear ではオン・オフの差を判別できなかった。 [先行10・オンの録音](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/audio/Low-on-01/output.wav) · [先行82・オンの録音](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/audio/High-on-01/output.wav) · [先行82・オフの再録音](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/audio/High-off-03/output.wav) · [単独 Linear の前回試験](seg-14-parameter-start-current.md#単独の-linear-でチェック前後を比較)

## 開始・終了時刻が同じ曲線の順序

開始保存値 **528**、終了保存値 **1792**（エディター換算で約0.344〜1.167秒）の Linear を作った。値は **12** または **78** で一定。Start From Current はすべてオフ。1本ずつの条件と、2件の `prcc` を **12 → 78**、**78 → 12** の順に並べた条件を比較した。矢印はレコードの順序を示す。2本とも値を保つ曲線で、個々の端点間の変化はない。

### 表示とクリック

値が一定の曲線は、持続時間分の塗りが広がらず、開始位置の細い縦線に見えた。単独では値78の方が線が高い。2本を重ねると開始位置は同じで、両方の並びで同じ位置に縦線が見えた。

![値12の曲線1本。開始位置の短い縦線](figures/param-order-15-constant-low.jpg)

![値78の曲線1本。開始位置の高い縦線](figures/param-order-16-constant-high.jpg)

![12、78の2件を開いた画面](figures/param-order-17-low-high.jpg)

![78、12の2件を開いた画面](figures/param-order-18-high-low.jpg)

この表示倍率で、横方向の持続区間にあたる **(390, 298)** と、縦線に沿う **(330, 296)**、**(330, 246)** をクリックした。どちらの並びでもこの3点では赤い曲線やハンドルが現れず、曲線の Properties は無効な破線表示のままだった。座標は1166 × 352 px の親ウィンドウ左上を原点とする。 [クリック時の表示と Properties の記録](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/curve-order-evidence.json)

![時間上は持続区間に入る点をクリック。選択されていない](figures/param-order-19-interior-click.jpg)

![縦線の下側をクリック。Properties は破線表示](figures/param-order-20-line-base-click.jpg)

![反対の並びで縦線の上側をクリック。Properties は破線表示](figures/param-order-21-line-top-click.jpg)

### 保存順と発音

新たに Project を開いて録音し、その後 Ctrl+S で再保存した。開始・終了とも同じ2件は、**入力どおりの順序**で保存された。以下は各条件2テイクの左の遅延成分係数とステレオの残響 RMS。

| 入力のレコード順 | 原版で再保存した順序 | 0.57〜0.71秒 | 0.84〜1.05秒 | 1.53〜1.95秒の残響 RMS |
| --- | --- | ---: | ---: | ---: |
| 12のみ | 12 | 0.035〜0.037 | 0.039〜0.052 | 0.00590 |
| 78のみ | 78 | 0.323〜0.329 | 0.333〜0.336 | 0.03837〜0.03838 |
| 12、78 | 12、78 | 0.329〜0.331 | 0.325〜0.333 | 0.03836〜0.03838 |
| 78、12 | 78、12 | 0.039〜0.044 | 0.039〜0.040 | 0.00589 |

この条件では、2件のうち**後ろにある曲線**を単独で再生したときに近い発音となった。0.84〜1.05秒の差分 RMS 中央値は **12、78 vs 78のみ** が **0.01456**、**78、12 vs 12のみ** が **0.01496**、2本の順序を入れ替えた条件同士が **0.06448**。同時開始の2件で終了時刻も等しい場合の観測。開始時刻をずらした後続試験では、Use Clocktime がオンの発音時刻と、エディター時間軸での換算に差があることを確認した。 [発音境界](seg-14-parameter-boundary-gestures.md) [12、78の録音](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/audio/Equal-low-high-01/output.wav) · [78、12の録音](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/audio/Equal-high-low-01/output.wav) · [同時開始2件の保存](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/saved/Equal-low-high-native.sgp) · [逆順の保存](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/saved/Equal-high-low-native.sgp)

## 終了時の状態

録音中は View の **Project Tree、Standard Toolbar、Status Bar、Transport Controls** を使用。終了時に **x50%** に戻し、元の Producer コピーを Project を閉じた状態で1件起動した。 [プロセス照合](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/captures/99-original-processes.json) · [画像の対応とハッシュ](../../../work/original-gui/SEG-14-parameter-curve-order/20261115T203037475Z/published-curve-order-figures.json)

![終了時の View。調査用の4項目がオン](figures/param-order-22-final-view.jpg)

