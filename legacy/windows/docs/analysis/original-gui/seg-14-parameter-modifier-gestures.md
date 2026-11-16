# SEG-14 Parameter Control の Ctrl・Shift による選択、移動と複製

2026-11-16。DirectMusic Producer 5.3.0.900 の診断用コピーで、**FarmGameProject > SfxAlarm > Echo1-WetDryMix** を観測した。Use Clocktime はオン、Alternate Tempo は **x50%**。左から **A、B、C** と呼ぶ3本の Linear 曲線を入れた。選択した曲線は赤い塗りと黒いハンドル、選択していない曲線は青で表示される。スクリーンショットの青い光と黒い矢印は操作ツールの目印。 [凍結入力と曲線レコード](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/fixture.json) · [発音境界とドラッグ中の表示](seg-14-parameter-boundary-gestures.md)

| 曲線 | 開始〜終了の保存値 | 始値 → 終値 |
| --- | ---: | ---: |
| A | 128〜420 | 20 → 62 |
| B | 700〜1100 | 36 → 82 |
| C | 1376〜1904 | 66 → 27 |

![比較を始める前の3本。左から A、B、C](figures/param-mod-01-three-curves.jpg)

### 入力条件

撮影用のコピー内で、マウスのメッセージに含まれる **MK_CONTROL（0x08）** と **MK_SHIFT（0x04）** のビットを操作ごとに指定した。クリックとドラッグ自体は操作ツールから行い、コピー内の診断用 DLL が指定位置に届いた左ボタンの押下から解放までの2ビットを設定した。押下・移動・解放の座標とその他のフラグは元のメッセージのまま。読み込んだ Parameter Control コンポーネントはインストール済みのものと SHA-256 が一致した。

**31操作** をメッセージ記録で照合し、**24件** の原版保存を読み取った。各操作の GetKeyState は Ctrl・Shift ともオフで、以下はメッセージに指定したビットへの反応。実キーボードでキーを押したまま行う操作は追試に残る。 [入力と原版保存の照合](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/modifier-gesture-evidence.json) · [受信メッセージ](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/app/modifier-messages.csv) · [診断用コード](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/tools/modifier_probe.cpp) · [実際の読み込みパス](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/tools/loaded-modules.json)

## クリックで追加選択と解除

座標は1166 × 352 px の親画面左上が原点。A は **(303, 287)**、C は **(442, 291)**、同じストリップの空欄は **(332, 282)** をクリックした。表の選択は赤い塗りとハンドルで照合した。クリックの試験後に保存した曲線3件は入力と一致した。 [各画面の選択と保存値](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/modifier-gesture-evidence.json)

| 直前の選択 | メッセージに指定したキー | クリック先 | 直後の選択 |
| --- | --- | --- | --- |
| A | なし | C | C |
| A | Ctrl | C | A、C |
| A、C | Ctrl | A | C |
| C | Ctrl | 空欄 | なし |
| A | Shift | C | C |
| C | Shift | C をもう一度 | C |
| C | Shift | 空欄 | C |
| A | Ctrl+Shift | C | A、C |
| A、C | Ctrl+Shift | C をもう一度 | A |

Ctrl では離れた曲線を追加でき、選択済みの曲線をクリックするとその曲線を外せた。A から C を選んだ各試行で、間にある B は青いままだった。Shift 単独の空欄クリックでは C を保持した。

![A の選択から修飾なしで C をクリック。選択は C のみ](figures/param-mod-02-plain-c.jpg)

![A の選択に Ctrl で C を追加。B は青](figures/param-mod-03-ctrl-add.jpg)

![A・C の選択から Ctrl で A を解除](figures/param-mod-04-ctrl-remove.jpg)

![Ctrl を指定して空欄をクリック。赤い選択が消える](figures/param-mod-05-ctrl-blank.jpg)

![A の選択から Shift で C をクリック。間の B は青](figures/param-mod-06-shift-click.jpg)

![Shift を指定して空欄をクリック。C の選択が残る](figures/param-mod-07-shift-blank.jpg)

![Ctrl+Shift を指定して C を追加](figures/param-mod-08-both-add.jpg)

![同じキーで C をもう一度クリック。A の選択が残る](figures/param-mod-09-both-remove.jpg)

## 曲線の本体をドラッグ

### 起点による違い

A の下端付近 **(303, 287)** から **(321, 279)** へドラッグした試行では、4つの修飾条件で選択だけが切り替わった。A を選択済みにして同じ点から通常ドラッグしても、その試行では曲線の時刻と値が動かなかった。これらのマウスメッセージでドラッグ中の捕捉は記録されなかった。

枠内の **(308, 275)** から **(334, 262)** に動かした試行では、移動中に原版のマウス捕捉を記録した。以下の比較はすべてこの同じ動き。変更後の A を **A′**、変更後の C を **C′** と書く。保存値は A′ が **382〜685、36.250 → 78.750**。C′ は **1634〜2163、82.500 → 43.750**。 [下端と枠内の入力・保存の照合](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/modifier-gesture-evidence.json)

![A の下端付近からドラッグ。選択した A の位置はそのまま](figures/param-mod-10-near-lower-edge.jpg)

![A の選択枠の内側から始めるドラッグ](figures/param-mod-11-interior-start.jpg)

![通常ドラッグ後。A が右上へ移る](figures/param-mod-12-interior-moved.jpg)

### 起点の曲線を選択していない場合

C のみを選んでから A の枠内を起点にした。Ctrl ビットが入った2条件では A が選択に加わり、**A と C が移動**した。Shift 単独を含む残り2条件は **A だけが移動**した。4条件とも保存された曲線は3件。

| メッセージに指定したキー | 解放後の選択 | 曲線の保存順 |
| --- | --- | --- |
| なし | A′ | A′、B、C |
| Ctrl | A′、C′ | A′、B、C′ |
| Shift | A′ | A′、B、C |
| Ctrl+Shift | A′、C′ | A′、B、C′ |

![C を選択してから修飾なしで A をドラッグ。A のみが移動](figures/param-mod-13-unselected-plain.jpg)

![C を選択してから Ctrl で A をドラッグ。A と C が移動](figures/param-mod-14-unselected-ctrl.jpg)

![C を選択してから Shift で A をドラッグ。A のみが移動](figures/param-mod-15-unselected-shift.jpg)

![C を選択してから Ctrl+Shift で A をドラッグ。A と C が移動](figures/param-mod-16-unselected-both.jpg)

### 起点の曲線を選択済みの場合

A だけを選んでから同じドラッグを行った。Ctrl ビットが入ると **A′ と元の A が両方残り**、保存順の末尾に元の A が入った。この2試行の解放後は4本とも青だった。通常と Shift 単独では A を移動し、保存は3件。

| 開始時の選択 | メッセージに指定したキー | 結果 | 曲線の保存順 |
| --- | --- | --- | --- |
| A | なし | A を移動 | A′、B、C |
| A | Ctrl | A を複製 | A′、B、C、A |
| A | Shift | A を移動 | A′、B、C |
| A | Ctrl+Shift | A を複製 | A′、B、C、A |
| A、C | なし | A と C を移動 | A′、B、C′ |
| A、C | Ctrl | A と C を複製 | A′、B、C′、C、A |

2本を選んだ場合は、先に C をクリックし、Ctrl を指定したクリックで A を加えた。通常ドラッグでは離れた2本を一括で移動し、B の時刻と値を保った。Ctrl 付きドラッグでは元の A、C も残った。 [Ctrl の単独複製とグループ複製](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/modifier-gesture-evidence.json)

![A を選択済みで Ctrl ドラッグ。左に元の A が残る](figures/param-mod-17-selected-ctrl.jpg)

![A を選択済みで Shift ドラッグ。右上の位置へ移動](figures/param-mod-18-selected-shift.jpg)

![A を選択済みで Ctrl+Shift ドラッグ。元の A と複製が残る](figures/param-mod-19-selected-both.jpg)

![離れた A と C を選択してドラッグする直前](figures/param-mod-20-disjoint-selection.jpg)

![修飾なしのドラッグ後。選択した両方の曲線が移動](figures/param-mod-21-move-two.jpg)

![Ctrl ドラッグ後。元の位置と移動先の両方に曲線が残る](figures/param-mod-22-copy-two.jpg)

## 右上ハンドルをドラッグ

A を選択済みにし、右上ハンドル **(318, 254)** を **(334, 241)** へ動かした。なし、Ctrl、Shift、Ctrl+Shift の **4条件で同じ保存値**。A の開始は **127**、終了 **587**、始値 **20**、終値 **78.750** になった。A、B、C の3件を保ち、B と C の時刻と値は元と一致した。 [4条件の原版保存](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/modifier-gesture-evidence.json)

![右上ハンドルの変更前。A だけを選択](figures/param-mod-23-handle-start.jpg)

![修飾なしで右上ハンドルを動かした後](figures/param-mod-24-handle-plain.jpg)

![Ctrl を指定した右上ハンドルのドラッグ後](figures/param-mod-25-handle-ctrl.jpg)

![Shift を指定した右上ハンドルのドラッグ後](figures/param-mod-26-handle-shift.jpg)

![Ctrl+Shift を指定した右上ハンドルのドラッグ後](figures/param-mod-27-handle-both.jpg)

## Ctrl で複製した曲線を開き直す

A の Ctrl ドラッグで保存した4件を Project を閉じて開き直すと、画面では元の A と複製区間 A′ が重なって見えた。別の Project に同じ保存ファイルを複製し、再保存する前に A′ をクリックして Properties を開いた。**Start Value は 36.000、End Value は 79.000**。その時点でディスク上の A′ は **36.250 → 78.750** のまま。Ctrl+S すると、保存値も **36 → 79** になった。

再保存時は **A、A′、B、C** の開始時刻順。A′ の時刻 **382〜685** と4件の曲線数は保持した。 [複製直後の原版保存](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/saved/Body-ctrl-interior-native.sgp) · [再保存前の Properties と保存値の照合](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/modifier-gesture-evidence.json) · [再保存後のファイル](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/saved/Body-readback-resaved.sgp)

![Project を開き直すと、元の A と複製区間の重なりが見える](figures/param-mod-28-copy-reopened.jpg)

![再保存前に開いた複製区間の Properties。端点は 36.000 と 79.000](figures/param-mod-29-copy-properties.jpg)

## 終了時の状態

診断用コピーは通常終了し、開始時に使っていたコピーを **Project を閉じた状態で1件** 起動した。Alternate Tempo は **x50%**。 [プロセス照合](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/captures/99-original-processes.json) · [画像の出典とハッシュ](../../../work/original-gui/SEG-14-parameter-modifier-gestures/20261115T212238609Z/published-modifier-figures.json)

![終了時の View。調査用の4項目だけがオン](figures/param-mod-30-final-view.jpg)

