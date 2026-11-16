# SEG-03　Timeline の横スクロール、横ズームと表示の保存

[調査計画](README.md) · [Timeline の初回観測](seg-02-03-viewport.md) · [素材の作成](seg-01-create-length.md) · [実行記録](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/run.json) · [画像対応表](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/published-figures.json) · [画像座標と保存値の照合](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。Project Tree、Standard Toolbar、Transport Controls、Status Bar を表示し、Segment 子ウィンドウは最大化した。画像上の座標は、各本体画像の左上を原点とする。黒い矢印と青い光は操作ツールの表示。

別の7小節の素材で、Producer の外寸をそろえて Windows の 100% と 125% のルーラー、横ズーム、縦横スクロールを比較した。 [表示スケールの比較](seg-03-04-display-scale.md)

## 入力と起動時の差

先行試験の `LengthCreate.pro` と参照ファイルを専用の試験フォルダーへコピーした。TimeSig・Chord・Band を持つ999小節の `MeasureMax.sgp` をダブルクリックすると、Tree には論理行が現れたが、子ウィンドウが白い状態で Producer が異常終了した。2026-11-15 13:57:20（日本時間）、PID 15024、Application Error の障害モジュールは `MFC42.DLL`、例外コード `0xc0000005`、オフセット `0x0000bd8a`。このファイルを開いた1回の結果で、トラック構成や文書状態の切り分けは未実施。元の素材と試験コピーの .sgp は SHA-256 が一致した。 [障害ログ](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/after-first-open-events.json)

プロセス0件を確認して同じ EXE を1件起動し、専用の `ViewportCases` Project を新規作成した。`ShortOne`（1小節）と `Long999`（999小節）はどちらも Number Measures で作り、Add New Tracks は Cancel。4/4、1拍4グリッド、1小節3,072クロックの TimeSig Track だけを持つ。初期の横倍率は0.03125 px/クロック、1小節96 px。ShortOne は1小節分が左側に収まり、Long999 は最大化時に1〜11の番号が見える。 [ShortOne の初期保存](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/saved/017-baseline-ShortOne.sgp) · [Long999 の初期保存](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/saved/018-baseline-Long999.sgp)

![MeasureMax.sgp の読込途中。Tree に名前が出て子の白い領域が表示されたが、ルーラーを描く前に異常終了](figures/seg-horiz-view-01-original-open-fault.jpg)

![新規作成した ShortOne の初期表示。96 pxの1小節が全体表示される](figures/seg-horiz-view-02-short-baseline.jpg)

![Long999 の初期表示。1〜11小節と左端の小さいつまみ](figures/seg-horiz-view-03-long-baseline.jpg)

## 横スクロールの入口と端の動作

下端の横スクロールバーは、左端の矢印、軌道、つまみ、右端の矢印の順。その右に虫眼鏡の + と −、Timeline の右辺に縦スクロールバー。横スクロールで動くのはルーラーとトラック時間領域。Project Tree、TimeSig 名、時計・音符ボタンは固定され、最大化時の時間領域との境界は x≒273。先頭の4/4イベントが画面外へ出ると、最初に見える次の小節境界に薄い `4/4` が表示された。

| 操作 | 最大化 1280 × 752 px での結果 |
| --- | --- |
| 左端にいる状態で左矢印 | 第1小節の境界位置を保つ |
| 右矢印1回 | 第2小節の黒線が x=369 から x=347 へ22 px移動。第1小節の番号が隠れる |
| つまみの右にある軌道を1回クリック | 742 px先へ送られ、最初に完全に見える番号は9 |
| つまみの左にある軌道を1回クリック | 右矢印を1回押した直後の位置へ戻る |
| TimeSig 行の上で縦、続いて横ホイール | `scrollY=120`、`scrollX=120` を別々に送った試行で、小節境界は同じ位置。高さが収まる1トラックの構成で観測 |
| 左寄りのつまみを x=205 から x=701 までドラッグ | 484小節の先頭が x≒303 に来る |
| つまみを右矢印近くまでドラッグ | 990〜999小節の番号が見え、999小節の右端は Timeline の右端 |
| 右終端で右矢印 | 小節境界は同じ位置に留まる |

横移動量はルーラーの黒い小節境界から読み取った。UI Automation の横スクロールバー ID 103 は、画面上で上記の移動が起きても `Value: 0` を返した。手順と移動結果は画像を基準にして照合できる。 [座標の読み取りコード](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/measure-ruler.ps1) · [座標記録](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/ruler-pixels.json) · [縦ホイールと複数トラック](seg-04-headers-groups-scroll.md)

![先頭で左矢印を押しても第1小節の位置を保つ](figures/seg-horiz-view-04-left-clamp.jpg)

![右矢印1回。2小節の境界が22 px左へ移り、左端の拍子表示が薄い](figures/seg-horiz-view-05-right-arrow.jpg)

![つまみ右の軌道を1回クリック。9小節付近まで進む](figures/seg-horiz-view-06-page-right.jpg)

![つまみ左の軌道を1回クリック。右矢印1回の位置に戻る](figures/seg-horiz-view-07-page-left.jpg)

![TimeSig 行の上で縦ホイールを送った後。ルーラー位置は同じ](figures/seg-horiz-view-08-vertical-wheel.jpg)

![同じ行の上で横ホイールを送った後。ルーラー位置は同じ](figures/seg-horiz-view-09-horizontal-wheel.jpg)

![つまみを中間に引いた結果。先頭の完全な小節番号は484](figures/seg-horiz-view-10-thumb-middle.jpg)

![最大化でつまみを右端へ。990〜999小節が見える](figures/seg-horiz-view-11-thumb-end.jpg)

![右終端で右矢印を押しても999小節の端が動かない](figures/seg-horiz-view-12-right-clamp.jpg)

### 本体幅の違い

子を最大化したまま、本体の最大化を解除すると 946 × 536 px。下の Status Bar 右端の斜線を左へ引くと 531 × 536 pxになった。通常幅から狭幅にすると横スクロールの左位置を保ち、右側の見える小節が減った。各幅でつまみを左端へ戻し、96 px/小節で右矢印1回、つまみ右側の軌道1回を順に操作した。

| 本体の幅 | 右矢印1回 | ページ右1回 | 先頭からの合計 |
| ---: | ---: | ---: | ---: |
| 1280 px | 22 px | 742 px | 764 px |
| 946 px | 22 px | 485 px | 507 px |
| 531 px | 22 px | 173 px | 195 px |

幅531 pxの右終端では998・999の番号が見える。右矢印を押してもそれ以上進まない。狭幅の終端側で広げた試行では右端に999小節の終わりを表示したまま、左側が増えた。画面外を終点とするドラッグが操作ツールで拒否されたため、Alt+Space → サイズ変更 → 右矢印でいったん幅1081 px、斜線のグリップで幅946 pxに戻し、再最大化した。

![本体を通常サイズへ戻した直後。左の表示位置が残り、右側が切り詰められる](figures/seg-horiz-view-13-normal-frame.jpg)

![通常幅で横つまみを先頭へ戻した状態](figures/seg-horiz-view-14-normal-start.jpg)

![通常幅で右矢印1回。2小節の境界が22 px左へ](figures/seg-horiz-view-15-normal-arrow.jpg)

![通常幅で1ページ右へ送った結果。7小節が x=343 付近](figures/seg-horiz-view-16-normal-page.jpg)

![通常幅から本体を狭めた直後。7小節の境界の位置は同じ](figures/seg-horiz-view-17-narrow-same-offset.jpg)

![狭幅で先頭から右矢印1回。2と3小節が見える](figures/seg-horiz-view-18-narrow-arrow.jpg)

![狭幅で1ページ右へ送った結果。4小節の境界は x=367 付近](figures/seg-horiz-view-19-narrow-page.jpg)

![幅531 pxで右終端へ。998・999小節の番号が見える](figures/seg-horiz-view-20-narrow-end.jpg)

![横幅を広げると、999小節の終端を保ちながら左に表示範囲が広がる](figures/seg-horiz-view-21-wide-at-end.jpg)

## ズームが基準にする位置

1. 中間の TimeSig 行をクリックして、赤い位置線を x=745、Status Bar の Offset を `00:16:15.208` に置いた。小節の選択範囲は濃い帯になる。 + を1回押すと96から120 px/小節、− を1回押すと96に戻る。どちらでも x=745 を保ち、先頭側の小節番号は484 → 485 → 484。
2. 赤い位置線を中間に残したまま、横つまみを右終端へドラッグ。990〜999小節が見え、位置線は画面外。この状態で − を1回押すと第1小節が左端に来る。次に + を1回押すと先頭側は99小節。操作を通して Offset は `00:16:15.208` を保った。
3. 再度右終端へスクロールし、今度は見えている998小節に赤い位置線を置いた。位置線 x=1115、Offset `00:33:15.020`。縮小すると右端は999小節の終端に留まり、位置線は x=1144 へ動いた。続けて拡大すると位置線は x=1143、999小節の残りが右外へ見切れた。
4. 狭幅の右終端でも、見えている範囲の x=430 に置いた位置線は、拡大・縮小で同じ x を保った。

![中央付近の TimeSig 行をクリックし、x=745 に赤い位置線を置く](figures/seg-horiz-view-22-zoom-anchor-base.jpg)

![拡大すると1小節120 pxになる。位置線は x=745](figures/seg-horiz-view-23-zoom-anchor-in.jpg)

![縮小して96 pxに戻る。位置線は x=745](figures/seg-horiz-view-24-zoom-anchor-out.jpg)

![位置線を中間に残したまま右終端から縮小すると、表示が第1小節へ移る](figures/seg-horiz-view-25-zoom-offscreen-out.jpg)

![続いて拡大すると左側は99小節付近。Offset は元の中間位置](figures/seg-horiz-view-26-zoom-offscreen-in.jpg)

![右終端に移動し直し、見える範囲の998小節側に位置線を置いた](figures/seg-horiz-view-27-zoom-near-end-base.jpg)

![位置線が終端付近にある場合の縮小。999小節右端が画面右端に残る](figures/seg-horiz-view-28-zoom-near-end-out.jpg)

![拡大で位置線はほぼ同じ横位置。999小節の右側が見切れる](figures/seg-horiz-view-29-zoom-near-end-in.jpg)

![狭幅の終端側で位置線を x=430 に置く](figures/seg-horiz-view-30-narrow-zoom-base.jpg)

![狭幅で拡大。位置線は x=430](figures/seg-horiz-view-31-narrow-zoom-in.jpg)

![狭幅で縮小。位置線は x=430](figures/seg-horiz-view-32-narrow-zoom-out.jpg)

### 時計と音符のボタン

TimeSig 左上の時計は時刻ルーラー、音符は小節ルーラーの切り替え。初期は下段に小節番号。時計を押すと上段に `3:15` などの時刻が追加される。音符を押して小節を隠すと時刻だけが残り、この倍率では主要な時刻ラベルの間隔が広がった。時刻だけの状態で時計を押しても時刻表示を保つ。音符を押して両段に戻してから時計を押すと、小節だけに戻った。これらの切り替えで横の格子位置と Offset は同じだった。

![時計ボタンを押すと時刻と小節番号が2段に並ぶ](figures/seg-horiz-view-33-ruler-both.jpg)

![音符ボタンを押した後。小節番号が消え、時刻表示が残る](figures/seg-horiz-view-34-ruler-clock-only.jpg)

![時刻だけの状態で時計ボタンを押しても時刻が残る](figures/seg-horiz-view-35-ruler-last-stays.jpg)

![音符を再表示してから時計を押すと、小節番号だけの表示へ戻る](figures/seg-horiz-view-36-ruler-music-only.jpg)

## 横ズームの最小・最大

右下の + / − に加え、TimeSig ヘッダーの右クリックには `Horiz Zoom In`（I）と `Horiz Zoom Out`（O）がある。I で1段拡大、O で1段縮小を確認。小節幅は `sgdl/segd` オフセット16の倍精度値に3,072を掛け、画面の基準値96 pxと照合した。

| 状態 | 保存値（px/クロック） | 1小節の換算 | 画面とコマンド |
| --- | ---: | ---: | --- |
| 初期値 | 0.03125 | 96 px | ShortOne の全体が収まる。左や右の矢印、軌道のクリックで小節位置は変わらなかった |
| 最小 | 0.0033554432 | 約10.31 px | 両 Segment で一致。0.8倍を初期値から10段繰り返した値。追加の − を押して保存しても値とファイルは同じ。右クリックの Horiz Zoom Out が灰色 |
| 最大 | 0.7105427357601007 | 約2,182.79 px | 両 Segment で一致。1.25倍を初期値から14段繰り返した値。Long999 はさらに + を8回押しても保存値とファイルが同じ。ShortOne の Horiz Zoom In が灰色 |

最小でも Long999 の全長は約10,298 px相当で、画面幅より広い。小節番号が重なる。最大では1小節の ShortOne でも右側が見切れ、つまみで右端へ移動できる。右端で右矢印は同じ位置、左矢印は先頭側へ戻る。通常幅・狭幅では、横に入る範囲がさらに減った。 [最小の .sgp](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/saved/062-long-zoom-down-12-Long999.sgp) · [最大の .sgp](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/saved/073-long-zoom-up-32-Long999.sgp)

![999小節の縮小限界。約10.3 px/小節で番号が重なり、横スクロールは必要](figures/seg-horiz-view-37-long-zoom-min.jpg)

![縮小限界の右クリックメニュー。Horiz Zoom Out が灰色](figures/seg-horiz-view-38-zoom-min-menu.jpg)

![Iキーで縮小限界から1段拡大](figures/seg-horiz-view-39-zoom-key-i.jpg)

![999小節の拡大限界。表示幅は1小節分より狭い](figures/seg-horiz-view-40-long-zoom-max.jpg)

![全体が見えている1小節で右矢印を試しても位置は変わらない](figures/seg-horiz-view-41-short-fit.jpg)

![1小節の縮小限界。同じ約10.3 pxに格子と4/4表示が詰まる](figures/seg-horiz-view-42-short-zoom-min.jpg)

![1小節でも拡大限界では右が見切れ、つまみが短くなる](figures/seg-horiz-view-43-short-zoom-max.jpg)

![拡大限界の右クリックメニュー。Horiz Zoom In が灰色](figures/seg-horiz-view-44-zoom-max-menu.jpg)

![1小節を拡大して右端に移動すると番号1と赤い先頭位置線は画面外](figures/seg-horiz-view-45-short-max-right.jpg)

![左矢印で拍線が右に移動し、見える範囲が先頭側へ戻る](figures/seg-horiz-view-46-short-max-left.jpg)

![拡大した1小節を通常幅で部分表示](figures/seg-horiz-view-47-short-normal-maxzoom.jpg)

![幅531 px。拡大した1小節のさらに小さい範囲だけが入る](figures/seg-horiz-view-48-short-narrow-maxzoom.jpg)

## 表示の保持と再読込

2つの子を開いたまま Long999 と ShortOne を切り替えた。Long999 に戻ると最大倍率、終端側の表示と赤い位置線が残っていた。次に Long999 を120 px/小節に変更し、503〜510の番号が見える中間へスクロール。時刻と小節を両方オンにし、x=651 に赤線を置く。Offset は `00:16:49.750`、選択された TimeSig の範囲は濃い帯。Ctrl+S で保存したファイルの `segd` オフセット16は約0.0390625、オフセット128は約1,541,324.8。後者を横の先頭クロックとして計算した503小節の境界 x=305 は、保存時と再読込時の画像に一致した。

| 操作 | 開いた直後に確認した状態 |
| --- | --- |
| Long999 の子だけ閉じ、Tree の論理行をダブルクリック | Add New Tracks が開く。Cancel 後も503〜510、120 px/小節を維持。Offset はゼロ、赤線と選択色は表示範囲内から消え、ルーラーは小節だけ |
| Project を閉じ、Producer を通常終了、0件を確認して別起動 | 保存した .sgp の試験コピーを開く。同じ503〜510の位置と倍率、Offset ゼロ、小節ルーラーのみ |

Project 保存時に Long999 の上書き確認が出たため、`No All` で先に Ctrl+S した状態を維持した。再読込用のコピーとセッションの .sgp は、固定した保存値と SHA-256 が一致した。読み直した2つの画像の黒い小節境界は同じ位置だった。Project を閉じ、元の通常寸法946 × 536 pxと最大化表示、View の4項目を確認し、応答している1プロセスを残した。各写真は操作後の状態を撮影した。押下中のポインターは追試対象。後続の検証では、4/4→6/8をまたぐ表示、グリッド、画面内の位置線を3種類の幅で比較した。 [拍子変更のルーラーと薄いラベル](seg-03-09-meter-viewport.md) [保存時の .sgp](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/saved/103-long-viewport-save-Long999.sgp) · [保存値の照合コード](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/audit.py) · [最終プロセス](../../../work/original-gui/SEG-03-horizontal-viewport/20261115T045629456Z/final-process.json)

![開いたまま ShortOne から Long999 に戻ると、倍率・右端側の位置・赤線が残る](figures/seg-horiz-view-49-switch-keeps-viewport.jpg)

![保存時の表示。503〜510、小節と時刻の2段、赤線と選択がある](figures/seg-horiz-view-50-saved-viewport.jpg)

![子を閉じて開き直すと小節範囲と倍率が復元。Offset は0、赤線と時刻段は見えない](figures/seg-horiz-view-51-reopened-child.jpg)

![通常終了後に別プロセスで読み込んだ同じ保存状態。503〜510が同じ位置](figures/seg-horiz-view-52-reopened-process.jpg)

![検証を終えた View の4項目](figures/seg-horiz-view-53-final-view.jpg)
