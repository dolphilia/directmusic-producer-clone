# SEG-14 Parameter Control の発音境界とドラッグ中の表示

2026-11-16。DirectMusic Producer 5.3.0.900 のコピーで **FarmGameProject > SfxAlarm > Echo1-WetDryMix** を観測した。音声は前回と同じ Wave、埋め込み AudioPath、PChannel 11 を使用。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。画面の黒い矢印と青い光は操作ツールの目印。Windows が報告するカーソルは別途採取した。 [比較素材とハッシュ](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/fixture.json) · [前回の同時開始と先行値](seg-14-parameter-curve-order.md)

## 保存値が同じ場合の Use Clocktime と発音

WetDryMix **12** の先行曲線を、開始 `0`・終了 `2048` で配置した。後続は値 **78** で一定、終了は `1480`。後続の開始保存値を **600** と **1100** にした2つの素材を開いた。単独の値12と78は、いずれも開始 `0`・終了 `2048`。全曲線は Linear、Start From Current はオフ。Alternate Tempo は **x100%**。 [入力レコード](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/fixture.json)

後続が開始保存値600の素材では、**Use Clocktime** をオンにした状態から同じエディターの **Flags** でチェックを外し、Ctrl+S で別の観測用ファイルに保存した。トラックの `trkx` は **0x50 → 0x10**。先行と後続の `prcc` の時刻、端点、順序は一致した。対象の `proh` の時間形式 GUID は、前後とも `93ad712b-daa0-4ffe-bc81-b0ce500fcdd9`。 [保存構造の照合](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/boundary-gesture-evidence.json)

同じ時刻を持つ表示用素材では、曲線内をクリックできるように終端値だけを1下げた。値 **78 → 77** の後続曲線を選ぶと、**Use Clocktime** がオンでも **Start Time** の **Min / Sec / Grid / Ms** は **0 / 0 / 1 / 390**、**End Time** は **0 / 0 / 1 / 963** と表示された。録音には値が一定の版を使用した。

![Flags。Enable Play と Use Clocktime がオン](figures/param-boundary-01-clocktime-on.jpg)

![開始保存値600の曲線を Properties に表示。Start Time の Ms は390](figures/param-boundary-02-curve-time.jpg)

![Use Clocktime を外した直後。Enable Play はオンを保持](figures/param-boundary-03-clocktime-off.jpg)

### 録音上の切り替わり

単独の2条件、Use Clocktime がオンの重なり2条件、エディターでオフに切り替えた重なり1条件を各2回、計 **10テイク** 録音した。すべて **Play From Start**、48 kHz・32-bit 浮動小数点・ステレオの WASAPI ループバック。原音の冒頭0.18秒との相関で整列した。

12 ms の窓ごとに、単独12と単独78の整列波形を両端として、2本の録音がどの程度78に近いかを推定した。単独の全テイク組み合わせに対して `((H−L)·(X−L))/||H−L||²` を求め、その中央値を時刻ごとの値とした。窓中心は5 ms刻み。表は、推定値が0.50以上の窓が5つ続いた最初の窓。各条件の2テイクで同じ結果だった。解析窓は音源の発音開始を基準とする。 [音声と窓ごとの推定値](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/boundary-audio-audit.json) · [解析コード](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/measure_boundary.py)

| 後続の開始保存値 | Use Clocktime | エディター時間軸での換算 | 最初の窓の中心 | 窓の範囲 |
| ---: | --- | ---: | ---: | ---: |
| 600 | オン | 約0.391秒。Properties の Ms は390 | **0.605秒** | 0.599〜0.611秒 |
| 1100 | オン | 約0.716秒 | **1.105秒** | 1.099〜1.111秒 |
| 600 | オフ | 約0.391秒 | **0.395秒** | 0.389〜0.401秒 |

同じ保存値600でも、チェックを外すとこの窓の中心が **0.210秒早まった**。オンの2条件は保存値をミリ秒として読んだ時刻の近くで出力が変わり、保存値を500増やすと窓の中心も0.500秒遅れた。オフの600は音楽クロックを時間軸で換算した位置付近に現れた。表の値はこの条件で観測した発音の変化範囲。各重なり条件の1.53〜1.95秒の残響 RMS は **0.03837〜0.03839**で、値78単独の **0.03836〜0.03838** に近かった。 [600・オン](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/audio/M-early-01/output.wav) · [1100・オン](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/audio/M-late-01/output.wav) · [600・オフ](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/audio/M-musical-01/output.wav)

![600・オンの再生中。後続曲線の縦線が手前にある](figures/param-boundary-04-early-playing.jpg)

![1100・オンの再生中。後続曲線の開始位置が右へ移る](figures/param-boundary-05-late-playing.jpg)

![600・オフの再生中](figures/param-boundary-06-musical-playing.jpg)

## 解放を処理する直前のドラッグ表示

曲線2本を持つ別の SfxAlarm 複製で、ドラッグの開始、解放を処理する直前、解放後を撮影した。座標は1166 × 352 px の親画面の左上を原点とする。

撮影用コピーは、ローカルのマニフェストで Parameter Control の読込を診断用 DLL に通した。DLL は同じ Parameter Control コンポーネントに処理を委譲する。マウスを捕捉したまま、元の **WM_LBUTTONUP** を取得した箇所で約3.5秒待たせ、元のメッセージをそのまま処理させた。座標、押下・解放イベントとスクリーンショットは通常の操作ツールから採取した。3試行で待機の開始・終了の時刻と撮影時刻を照合した。 [診断用 DLL のソース](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/tools/preview_probe.cpp) · [コピーに使ったマニフェスト](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/tools/preview.manifest) · [解放メッセージの時刻](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/app/preview-messages.csv) · [撮影と保存の照合](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/boundary-gesture-evidence.json)

### 新規描画

WetDryMix にフォーカスを置き **Insert** を押す。ステータスバーに開始値と **End** が出た。 **(342, 293) → (362, 261)** をドラッグすると、解放処理前には曲線のない区間に **点線の矩形** が現れた。ステータスバーは **Start 12.500, End 52.500**。解放後は矩形の位置に赤い曲線の塗り、枠とハンドルが現れ、値の表示は消えた。保存では **656〜851**、**12.500 → 52.500**、Sine の新しいレコードが加わった。

![Insert 後。開始値を示すステータスと既存の2本](figures/param-boundary-07-draw-start.jpg)

![解放処理前。点線枠と Start 12.500、End 52.500](figures/param-boundary-08-draw-preview.jpg)

![解放を処理した後。赤い曲線とハンドルが現れる](figures/param-boundary-09-draw-committed.jpg)

### 本体を移動

左の曲線をクリックして赤く選択し、塗りの内側から **(320, 285) → (351, 270)** へドラッグした。解放処理前は元の赤い曲線を描いたまま、移動先に点線枠が出る。ステータスバーに **Start 38.750, End 78.750** が表示された。解放後は点線枠の位置に曲線本体が移り、右の曲線は元の位置を保った。保存値は左の曲線が **128〜576 → 431〜881**、端点が **20 → 60** から **38.750 → 78.750** に変わった。撮影用コピーと通常のコピーでこの保存結果は一致した。

![移動を始める前。左の曲線を選択](figures/param-boundary-10-move-start.jpg)

![解放処理前。元の塗りと移動先の点線枠が同時に見える](figures/param-boundary-11-move-preview.jpg)

![解放後。移動先に赤い塗りが表示される](figures/param-boundary-12-move-committed.jpg)

### 右上ハンドルで端点を変える

左の曲線を選択し、右上ハンドルから **(333, 255) → (350, 241)** へドラッグした。解放処理前は、元の曲線の左端付近を保ったまま、点線枠の右上が伸びる。ステータスバーは **Start 20.000, End 77.500**。解放後は左の曲線の終点が右上に移った。左の曲線の保存値は開始 **128 → 127**、終了 **576 → 744**、終了値 **60 → 77.500**。開始値は20を保った。通常のコピーでも同じ保存値になった。

![右上ハンドルをドラッグする前](figures/param-boundary-13-resize-start.jpg)

![解放処理前。右上に伸びた点線枠と端点の値](figures/param-boundary-14-resize-preview.jpg)

![解放後。赤い曲線の終点が右上に移る](figures/param-boundary-15-resize-committed.jpg)

## ネイティブカーソルと修飾キーの記録

通常のコピーに対する3つのドラッグで、対象ウィンドウ付近の **GetCursorInfo** と左ボタンの押下状態を時系列で取得した。左ボタンの押下を採取できた行は、本体移動で **SizeAll**（四方向移動）、右上ハンドルで **SizeNESW**（右上・左下を結ぶ斜めサイズ変更）、新規描画で **Arrow**。新規描画の押下行には、原版がマウスを捕捉していた記録もある。カーソルのビットマップ採取は背景色だけになったため、形状名は Windows の標準カーソル識別子で照合した。 [本体移動のカーソル採取](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/tools/Cursor-move/samples.csv) · [右上ハンドル](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/tools/Cursor-resize/samples.csv) · [新規描画](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/tools/Cursor-create/samples.csv) · [採取コード](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/tools/cursor_trace.cpp)

Ctrl・Shift とクリックの組み合わせは、画面キーボードの Ctrl と、一時的に有効にした Sticky Keys で試した。押下の採取では各修飾キーの反応は出たが、左ボタンと同じ行では検出できなかった。掲載画面は2本目だけが赤くなった回。後続試験では診断用コピーにマウスメッセージの修飾ビットを指定し、選択とドラッグの保存を照合した。実キーボードを保持した入力は追試へ。Sticky Keys の設定は開始時の値に戻した。 [修飾キーの採取](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/boundary-gesture-evidence.json) · [設定の復元記録](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/tools/sticky-restoration.json) · [Ctrl・Shift 操作の後続試験](seg-14-parameter-modifier-gestures.md)

![Sticky Keys で Ctrl の併用を試したクリック。右の曲線だけが選択された](figures/param-boundary-16-ctrl-attempt.jpg)

![Shift の併用を試したクリック。右の曲線だけが選択された](figures/param-boundary-17-shift-attempt.jpg)

## 終了時の状態

撮影用コピーを終了し、開始時に使っていた Producer コピーを **Project を閉じた状態で1件** 起動した。Alternate Tempo は **x50%**。変更ファイルと資料は `legacy/windows/` 配下に保存した。 [プロセス照合](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/captures/99-original-processes.json) · [画像の出典とハッシュ](../../../work/original-gui/SEG-14-parameter-boundary-gestures/20261115T205207032Z/published-boundary-gesture-figures.json)

![終了時の View。調査用の4項目だけがオン](figures/param-boundary-18-final-view.jpg)

