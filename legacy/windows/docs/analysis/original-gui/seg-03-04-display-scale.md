# SEG-03・04　Windows の表示スケールと Segment エディター

2026-11-16、Windows 11 の解像度 1280 × 800 px で、原版コピーの同じ Segment を Windows の表示スケール 100% と 125% で開いた。外寸 953 × 275 px の本体で比較すると、小節線の間隔は 58.6 px から 73.2 px に広がり、100% の初期画面では Chords と Guide の上端まで見え、125% では Tempo と TimeSig までが見えた。Project Tree の仕切りは両方で動き、トラック名と Timeline の境界をドラッグしても列幅は変わらなかった。 [調査計画](README.md) · [横ズーム](seg-03-horizontal-viewport.md) · [グループ、ヘッダーとスクロール](seg-04-headers-groups-scroll.md)

掲載22枚。各座標は対象ウィンドウを撮った画像の左上が原点で、単位は画像の実ピクセル。黒い大きな矢印と青い光は操作ツールの表示。右下の透かしと Properties 上部のスクリーンキーボードは取得時に重なっていた Windows の表示。 [画像の取得元と SHA-256](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/published-figures.json) · [画像の寸法と座標の検証](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/audit.json)

## 入力と表示条件

- 過去のトラック調査で使った 7 小節・1/4 の `DenseStrips.sgp` と `TrackHeaders.pro` を固定し、100% の基準、125%、100% に戻した対照にそれぞれ作業コピーを用意した。3条件とも同じ `DmusGuiPatternStyle.exe` を使い、条件を替える前に終了を確認した。 [素材と実行ファイル](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/fixture.json) · [作業コピーの準備](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/prepare_display_scale.py)
- View で Project Tree、Standard Toolbar、Status Bar、Transport Controls を有効にした。Segment 子ウィンドウは MDI 作業領域に最大化。Transport の再生速度は `x 50%` で、Timeline の横ズームは各入力の保存時の値から開始した。
- Windows の「設定 → システム → ディスプレイ → 拡大/縮小」で選べたのは 100%（推奨）と 125%。解像度は 1280 × 800 px。通常サイズの Producer を比較し、125% と復元後の 100% では外寸を 953 × 275 px にそろえた。スクリーンキーボードとの重なりを避けるため、親の画面原点はそれぞれ (204, 470) と (204, 426)。 [開始時](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/00-display-before.json) · [125% 適用](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/13-display-applied.json) · [100% 復元](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/30-display-restored.json)

| 条件 | Producer の本体画像 | Windows 設定の DPI | Producer の DPI | 初期の小節線の間隔 | 初期の縦表示 |
| --- | ---: | ---: | ---: | ---: | --- |
| 開始時 100% | 946 × 352 px | 96 | 96 | 58.6 px | Tempo、TimeSig、Chords、Guide とピアノロールの途中 |
| 125% | 953 × 275 px | 120 | 96 | 73.2 px | Tempo、TimeSig の途中 |
| 復元後 100% | 953 × 275 px | 96 | 96 | 58.6 px | Tempo、TimeSig、Chords、Guide とピアノロールの上端 |

DPI は `GetDpiForWindow`、認識状態は `GetWindowDpiAwarenessContext` と `GetAwarenessFromDpiAwarenessContext`、外寸は DWM の拡張フレーム境界で取得した。Producer は3回とも DPI 認識状態 0（DPI unaware）で、GDI スケーリング用の認識コンテキストとの一致は false。画面上の小節間隔が約 1.25 倍になり、モデルレスの Properties も両辺が約 1.25 倍になったことは、Windows が表示全体を拡大した場合と整合する。 [基準の DPI](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/dpi-baseline.json) · [125% の DPI と外寸](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/dpi-scaled.json) · [復元後の DPI と外寸](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/dpi-restored.json)

![基準の100%。946 × 352 px。テンポ、拍子、コード、Guide と鍵盤および青いノートが見える](figures/seg-display-scale-01-reference.jpg)

![復元後の100%。953 × 275 px。Tempo、TimeSig、Chords と Guide の上端が見える](figures/seg-display-scale-02-matched-100.jpg)

![125%。同じ953 × 275 px。Tempo の全行と TimeSig の途中までが見える](figures/seg-display-scale-03-matched-125.jpg)

両条件とも初期画面で小節番号 1〜7 が見える。外寸を合わせた 100% では 7 小節分の終端が x738 付近、125% では x853 付近にある。100% では小節 1 の前にも灰色の領域が見える。125% の初期画面では小節 1 が時間領域の左端に接し、横ズーム後には灰色の領域が見えた。このため、開始位置の差を除いて間隔を比較するため、小節 2 と 7 の主線の差を 5 で割った。100% の対照では x386 と x679、125% では x414 と x780。 [座標の取得行と暗い画素](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/audit.json)

## Project Tree とトラック名の境界

Tree と MDI 作業領域の間の縦仕切りをつかむと、Tree の横幅が変わり、トラック名と時間領域は一緒に横へ移動した。トラック名の列は 100% で約 82 px、125% で約 103 px。横へ広げたときは、各倍率で同じ幅を保った。表の x はトラック名の左枠と時間領域の境界の代表座標。

| 条件と操作 | ドラッグの始点 → 終点 | トラック名の左枠 | 時間領域の境界 | 操作後 |
| --- | --- | --- | --- | --- |
| 基準 100%、Tree を広げる | (180, 289) → (242, 289) | x192 → x250 | x274 → x332 | 名前も Timeline も 58 px 右へ移動 |
| 基準 100%、内側の境界を引く | (332, 176) → (385, 176) | x250 → x250 | x332 → x332 | 時間領域の位置は同じ |
| 125%、Tree を広げる | (221, 191) → (289, 191) | x236 → x300 | x339 → x403 | 名前も Timeline も 64 px 右へ移動 |
| 125%、内側の境界を引く | (402, 220) → (459, 220) | x300 → x300 | x403 → x403 | TimeSig の時間領域が薄黄色になり、列幅は同じ |
| 125%、Tree を狭める | (285, 200) → (221, 200) | x300 → x231 | x403 → x334 | 開始時より 5 px 左まで戻る |

125% の最初の試行 (224, 203) → (286, 203) では幅が変わらず、(221, 191) で取り直した。100% の戻し操作も、開始時の幅との差が約 3 px 残った。今回の境界比較はドラッグ前後の位置と選択色を確認した。押下中のカーソル形状と各倍率でつかめる幅は、同じ条件での追試に残す。 [100% の操作座標](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/04-base-tree-widen.json) · [125% の操作座標](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/17-scaled-tree-retry.json) · [ポインターを撮った既存調査](seg-04-headers-groups-scroll.md)

![100%。Tree を右へ広げるとトラック名と時間領域が一緒に移動](figures/seg-display-scale-04-tree-100.jpg)

![100%。トラック名と時間領域の境界を右に引いた後も列幅を保持](figures/seg-display-scale-05-header-100.jpg)

![125%。Tree の右端を引き直して Tree が広がった状態](figures/seg-display-scale-06-tree-125.jpg)

![125%。内側の境界からのドラッグ後、TimeSig 行の時間領域が淡黄色になった状態](figures/seg-display-scale-07-header-125.jpg)

![125%。Tree の幅を狭め直して時間領域が左へ戻った状態](figures/seg-display-scale-08-tree-narrow-125.jpg)

## 横ズームとスクロール

| 操作 | 100%・953 × 275 px | 125%・953 × 275 px |
| --- | --- | --- |
| 右下の拡大を3回 | 小節 2〜5 の主線は x474、589、703、818。間隔約 114.7 px。小節番号 1〜5 が見える | 小節 2〜4 の主線は x593、736、879。間隔 143 px。小節番号 1〜4 が見える |
| 横のつまみを右端へ | 小節 4〜7 が全幅で見える。Tempo、TimeSig、Chord の先行値が薄い文字で左端に見える | 小節 5〜7 が全幅で見える。Tempo と TimeSig の先行値が左端に薄く見える |
| 縦の下矢印を3回 | ルーラーと小節 4〜7 の位置を保ち、Guide のトラック名、鍵盤、青いノートが見える | ルーラーと小節 5〜7 の位置を保ち、直前のトラックの下部と Guide の上端が見える |

横のつまみを動かしても左側のトラック名が残った。縦を下げるとトラックが上下に移り、上のルーラーと横スクロール位置は保持された。100% の横のつまみは (418, 244) → (874, 244)、下矢印は (940, 226)。125% のつまみは (448, 237) → (866, 237)、下矢印は (939, 217)。 [100% の横操作](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/36-restored-h-scroll.json) · [125% の横操作](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/25-scaled-h-scroll.json)

![100%。拡大を3回押した後の小節1〜5](figures/seg-display-scale-09-zoom-100.jpg)

![125%。拡大を3回押した後の小節1〜4](figures/seg-display-scale-10-zoom-125.jpg)

![100%。横スクロール終端の小節4〜7と薄い先行値](figures/seg-display-scale-11-horizontal-100.jpg)

![125%。横スクロール終端の小節5〜7と薄い先行値](figures/seg-display-scale-12-horizontal-125.jpg)

![100%。下矢印3回後に見える Guide の鍵盤とノート](figures/seg-display-scale-13-vertical-100.jpg)

![125%。下矢印3回後に見える Guide とノートの一部](figures/seg-display-scale-14-vertical-125.jpg)

## Segment Properties

Project Tree の論理行 `DenseStrips` を選び、F11 で開いた。Segment タブは名前 `DenseStrips`、Length `7 Bars`、Start at `1 / 1 / 1 / 0`、Use TimeSig of Track Group `1`。Boundary タブは `Start at next marker` のチェックボックス（オフ）、`Immediate` の選択欄、無効表示の Align Options が見える。両倍率で Boundary の下部が窓の端にかかり、Quick Response と最初の2つの Cut Off 項目の下は画面外になる。

100% の基準では Properties が 391 × 200 px、125% では 488 × 250 px。125% の画像はスクリーンキーボードが上の約 38 px に重なり、タイトルと閉じるボタンが隠れた。開いている状態で Esc を試すと表示が続き、Tree を操作できる状態で F11 を押すと閉じた。親の原点を (204, 470) から (204, 511) へ移してから F11 で開き直しても、Properties の原点は (643, 419) だった。この試行では Properties 自体をドラッグできるか確認できていない。 [100% のサイズ](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/07-base-props.json) · [125% のサイズ](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/20-scaled-props.json) · [親移動後の再表示](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/27-scaled-props-reopen.json)

![100%。Segment タブの欄と Properties のタイトル](figures/seg-display-scale-15-properties-100.jpg)

![100%。Boundary タブの表示と下端で切れる項目](figures/seg-display-scale-16-boundary-100.jpg)

![125%。Segment タブ。Windows スクリーンキーボードが上端に重なる](figures/seg-display-scale-17-properties-125.jpg)

![125%。拡大された Boundary タブと下端で切れる項目](figures/seg-display-scale-18-boundary-125.jpg)

![125%。Properties を閉じて親を画面上で41 px下へ移動した状態](figures/seg-display-scale-19-moved-owner-125.jpg)

![125%。移動後に F11 で開き直した Properties の位置と寸法](figures/seg-display-scale-20-palette-reopened-125.jpg)

## 表示の復元と保存の照合

125% で Project を閉じた際、`DenseStrips.sgp` の保存確認がスクリーンキーボードと重なった。Windows の表示を 100% に戻して表示欄を確認した後、見えるようになった `No All` の下端で閉じた。100% の対照試験を終えて、開始時と同じ原版コピーだけを起動した。Project は閉鎖、親ウィンドウは最大化、Transport は `x 50%`。View のチェックは Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。 [保存確認の対象とボタン](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/30-warning-confirm-a11y.json) · [最終プロセス](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/captures/99-original-processes.json)

閉鎖後の3つの `DenseStrips.sgp` は固定入力と SHA-256 が一致した。`TrackHeaders.pro` のハッシュは固定入力から変化した。3条件の閉鎖後の Project ファイルをそれぞれ保存し、入力と分けて参照できるようにした。 [100% の保存後](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/snapshots/scale100/TrackHeaders.pro) · [125% の保存後](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/snapshots/scale125/TrackHeaders.pro) · [復元後 100% の保存後](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/snapshots/scaleRestored/TrackHeaders.pro) · [素材と画像の検証手順](../../../work/original-gui/SEG-03-04-display-scale/20261116T043818791Z/publish_and_audit.ps1)

![最後に確認した View メニュー。チェックは調査用の4項目](figures/seg-display-scale-21-restored-view.jpg)

![開始時と同じ原版コピーを最大化し、Project を閉じた状態](figures/seg-display-scale-22-restored-idle.jpg)
