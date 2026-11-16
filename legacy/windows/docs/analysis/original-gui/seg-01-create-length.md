# SEG-01　新規作成の入口と Segment Length の入力境界

[調査計画](README.md) · [初回の Project と Segment 作成](seg-01-creation.md) · [作成済み Segment の Length](seg-10-properties-bounds.md) · [実行記録](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/run.json) · [画像対応表](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/published-figures.json) · [入力欄の値の照合](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/dialog-observations.json) · [保存値の照合](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved-audit.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピーで実施。本体の最大化時は 1280 × 752 px。Project Tree、Standard Toolbar、Transport Controls、Status Bar を表示した。作業開始時に起動していた1プロセスを使用し、作成・保存・追試はこの検証の作業ディレクトリ内で行った。青い光と黒い矢印は操作ツールの表示。

## 3つの入口と指定名

1. Project がない画面で **File → New…** を選んだ。`Create New File(s)` が開き、一覧先頭の Project が青く選択される。 `Use Default Names` はオン、`Name` は灰色。Esc で閉じると空の作業領域に戻った。
2. **Standard Toolbar の左端の New** をクリックすると同じ一覧が開く。Project を選択したまま OK を押すと `New Project` に進む。Project Name と Location を `LengthCreate` および今回の作業先に変更して確定した。Tree に Project だけが追加された。
3. この Project 行を選択して **Ctrl+N** を押した場合も、一覧の初期選択は Project、既定名はオンだった。既存の Segment が開いた状態から File と Standard の New を使った試行でも、同じ一覧が開いた。

一覧は Project、Audiopath、Band、Chordmap、Container、DLS Collection、Script、Segment、Style、Toolgraph、Wave の11項目。Segment を1回クリックすると選択は単独になり、Shift+下矢印で隣の Style を含む青い選択に広がる。この状態でも `Use Default Names` を外せる。外すと `Name` が有効になり、カーソルが名前欄に入った。Segment を単独選択して Ctrl+Space を押す試行では青い選択は残った。

Segment のみを選択して `MeasureMin` を入力し OK。Tree のファイル行は `MeasureMin.sgp`、子の論理行は `MeasureMin`。直後に白い Segment 子ウィンドウと `Segment Length` が開いた。

![Project 未読込の File メニューに New… と Ctrl+N](figures/seg-create-length-01-file-entry.jpg)

![File → New で開いた Create New File(s)。Project が青く選択されている](figures/seg-create-length-02-file-new.jpg)

![Standard の New で開いた同じ一覧](figures/seg-create-length-03-toolbar-new.jpg)

![Project を確定した直後の New Project。名前と保存先が入力できる](figures/seg-create-length-04-project-dialog.jpg)

![専用の空 Project LengthCreate が選択され、右は空の作業領域](figures/seg-create-length-05-project-created.jpg)

![Project 行から Ctrl+N で開いた一覧。初期項目は Project](figures/seg-create-length-06-ctrl-n.jpg)

![Segment から Shift+下矢印で Segment と Style を複数選択](figures/seg-create-length-07-type-range.jpg)

![複数選択中に Use Default Names を外すと名前欄へ入力できる](figures/seg-create-length-08-name-enabled.jpg)

![Segment を単独選択して Ctrl+Space を押した後も青い選択が残る](figures/seg-create-length-09-type-ctrl-space.jpg)

![Segment 単独選択で名前欄に MeasureMin を入力した画面](figures/seg-create-length-10-explicit-name.jpg)

![確定直後に MeasureMin.sgp と論理行が Tree に現れ、白い子ウィンドウの前に Segment Length が開く](figures/seg-create-length-11-creation-length.jpg)

## Length の初期画面と小節数

`Segment Length` は 506 × 230 px。上段は `Number Measures` と `Measures`、下段は `Clocktime` と `Minute`、`Second`、`Millisecond`。各欄の右に上下のスピンがある。さらに下に `Extension bars` と `Display pick-up bar`。右上に OK、Cancel が縦に並ぶ。初期値は Number Measures が選択、20小節、時間表示 `0:40:000`、無効な Clocktime 欄は 0分40秒0ミリ秒。Extension bars は0、ピックアップはオフ。

数値を置き換えるときは欄をクリック、Home → Shift+End で既存値を全選択し、数字キーで入力した。4/4、1拍768クロックのため、保存された1小節は3,072クロック。

| 入力と操作 | 観測した画面と結果 |
| --- | --- |
| Measures に `0` を入力 | 入力欄には0が見える。元が20の試行では右の時間表示は40秒のまま |
| `0` のあとに Tab | 欄を離れると1、右は `0:02:000`。1で下向きスピンを押しても1 |
| `0` を入力してフォーカスを移さず OK ボタンをクリック | 1小節の Timeline に進み、保存した `MeasureMin` は3,072クロック |
| マイナス記号、`a`、`9` を順に押す | 欄に残るのは9。換算は18秒 |
| `9999` を入力し Tab | 入る数字は3桁で999。換算は `33:18:000` |
| 999で上向きスピン | 999を保つ。確定・保存した `MeasureMax` は3,068,928クロック |
| 999の状態で Clocktime に切り替え、再度 Number Measures | Clocktime の欄には独立した既定値の0分40秒が出る。Number Measures に戻ると999 |

![Length 初期値。20小節、40秒、Extension bars 0、Display pick-up bar オフ](figures/seg-create-length-12-length-controls.jpg)

![小節数の入力欄に 0 が表示され、参照表示は入力前の40秒](figures/seg-create-length-13-measure-zero-typed.jpg)

![Tab 後に小節数が1に補正され、参照表示は2秒](figures/seg-create-length-14-measure-zero-tab.jpg)

![1小節で下向きスピンを押した後も1](figures/seg-create-length-15-measure-min-down.jpg)

### Add New Tracks

Length で OK を押すと、Timeline に初期 TimeSig 4/4 が描かれ、`名前 - Add New Tracks` が開く。一覧の最上段の Band Track が初期選択。右に OK と Cancel が縦に並ぶ。 `MeasureMin` では選択した行の単独クリック、Ctrl+Space、一覧下部の空白クリックと Space を試したところ、Band の青い選択が残った。無選択で OK を押したときの動作は未確認。Cancel すると初期 TimeSig の1行が残り、Ctrl+S で保存できた。

`MeasureMax` では Band をクリックして Shift+下矢印。Band と Chord の両方が青くなった。OK 後は Timeline 上で TimeSig、Chords、Bands の順。保存したトラックも `TIMS`、`cord`、`DMBT` の順だった。

![Add New Tracks の初期選択は先頭の Band Track](figures/seg-create-length-16-track-default.jpg)

![空白をクリックし Space を押した後も Band Track が青い](figures/seg-create-length-17-track-selection-remains.jpg)

![数値0を直接 OK にした結果。長さ1小節で TimeSig 4/4 のみ](figures/seg-create-length-18-measure-min-saved.jpg)

![マイナス記号と a に続いて9を入力した結果。小節欄は9](figures/seg-create-length-19-measures-numeric.jpg)

![9999 と打っても桁は3つまで](figures/seg-create-length-20-measures-9999.jpg)

![999小節から上向きスピンを押しても999。時間表示は33分18秒](figures/seg-create-length-21-measures-upper-spin.jpg)

![999小節から Clocktime を選ぶと、分秒欄は既定の0分40秒](figures/seg-create-length-22-measures-to-clock.jpg)

![小節指定へ戻すと999がそのまま表示される](figures/seg-create-length-23-clock-to-measures.jpg)

![Shift+下矢印で Band と Chord を選択して確定できる](figures/seg-create-length-24-tracks-range.jpg)

![999小節の先頭。TimeSig、Chords、Bands の順でトラックが現れる](figures/seg-create-length-25-measure-max-saved.jpg)

## Clocktime の入力と単位切替

Clocktime をクリックすると分・秒・ミリ秒が有効になり、小節数欄は灰色になる。右側の参考値は、現在の時刻に対して必要な小節数を示す。この試験では3.250秒で2小節、999分59秒999ミリ秒で30,000小節、ゼロで1小節と表示された。

| 入力と操作 | 観測した画面 |
| --- | --- |
| 初期の0分40秒から Minute に `9999` を入力し Tab | 999分40秒。参考値は29,990小節 |
| 999分で Minute の上向きスピン | 999分59秒999ミリ秒。参考値は30,000小節 |
| Minute を0に戻し、Second に `60` を入力して Tab | 編集中は60。Tab で1分0秒に繰り上がる。この試行で既に入っていた999ミリ秒はそのまま |
| Millisecond に `1000` を入力し Tab | 先頭3桁の100。秒は増えない |
| 1分0秒999ミリ秒で Millisecond の上向きスピン | 1分1秒0ミリ秒 |
| 0分3秒250ミリ秒を入力して Number Measures に切替 | 時刻側の参考値は2小節。切替後の小節数欄には元の20が残る |
| Clocktime を再選択 | 0分3秒250ミリ秒に戻る |

単位を切り替えても、各欄に最後に入力した値が保持された。`ClockPositive` は Clocktime を選んで3.250秒で確定し、追加トラックを Cancel。Timeline の格子は2小節目の途中で終わった。 `ClockMax` でも30,000小節の参考値は表示されたが、小節指定欄に切り替えると20、Clocktime に戻すと上限時刻が残った。

![Minute に9999を入力してフォーカスを移すと999分40秒](figures/seg-create-length-26-clock-minute-digits.jpg)

![999分で上向きスピンを押すと999分59秒999ミリ秒。参考値は30000小節](figures/seg-create-length-27-clock-upper-bound.jpg)

![Second を60と入力した直後の Clocktime](figures/seg-create-length-28-clock-second-typed.jpg)

![Tab 後の Second は0、Minute は1](figures/seg-create-length-29-clock-second-tab.jpg)

![Millisecond に1000を入力しても100まで](figures/seg-create-length-30-clock-ms-digits.jpg)

![999ミリ秒の上向きスピンでミリ秒0、秒が1増える](figures/seg-create-length-31-clock-ms-spin.jpg)

![3秒250ミリ秒の参考値は2小節](figures/seg-create-length-32-clock-3250.jpg)

![小節指定へ切り替えても編集値は既定の20小節](figures/seg-create-length-33-clock-3250-to-measures.jpg)

![Clocktime に戻すと3秒250ミリ秒が残る](figures/seg-create-length-34-clock-3250-restored.jpg)

![3.250秒の Timeline。2小節目の途中で格子が終わる](figures/seg-create-length-35-clock-3250-saved.jpg)

## Esc と複数ファイルの作成

`Create New File(s)` で Segment と Style を選択し、既定名を外して `NamedPair` を指定した。

1. OK で最初に Segment Length が開く。Measures を7、Extension bars を3にし、Display pick-up bar をオンにして Esc。
2. `NamedPair - Add New Tracks` が開く。ここも Esc で閉じると、Style エディターが前面に出た。Tree には `NamedPair.sgp` と `NamedPair.stp` が別行にあり、両方の論理名は `NamedPair`。
3. Style を保存し、Tree から Segment を前面に戻して保存した。Segment の Timeline は TimeSig のみ。保存された長さは既定20小節の61,440クロック。最初の Length に入力した7小節は破棄された。

![Segment と Style に対して共通の名前 NamedPair を指定](figures/seg-create-length-36-pair-single-name.jpg)

![Esc 前。7小節、Extension bars 3、Display pick-up bar をオン](figures/seg-create-length-37-pair-changes-before-esc.jpg)

![Length を Esc で閉じると Add New Tracks が現れる](figures/seg-create-length-38-pair-length-esc.jpg)

![Add New Tracks も Esc で閉じた後。NamedPair.sgp と .stp が残り Style が手前](figures/seg-create-length-39-pair-both-created.jpg)

![個別に保存した NamedPair の Segment。TimeSig 4/4 の既定 Timeline](figures/seg-create-length-40-pair-segment-saved.jpg)

## ゼロ、上限、保存値

ゼロは別の空 Project `LengthZero` に作成した。Clocktime を0分0秒0ミリ秒にしてミリ秒の下向きスピンを押すと0を保ち、参考値は `1 Measure`。OK で `Add New Tracks` が開いた。追加は Cancel し、保存した。最初から Timeline の小節目盛りと TimeSig の4/4は空だった。左の `1: TimeSig` 行は表示される。Project を閉じて同じプロセスで開き直し、ファイル行をダブルクリックすると Add New Tracks が再び開いた。Cancel 後も Timeline は空で、F11 の Segment Properties は `0:00:000`。

上限時刻は `LengthCreate` の `ClockMax` で999分59秒999ミリ秒を選択したまま OK、トラック追加は Cancel して保存。Timeline 先頭は小節目盛りと4/4を描画した。Project を閉じて開き直し、再度 Add New Tracks を取り消した後の Segment Properties は `999:59:999`。

表の音楽長と参照時間長は、保存した RIFF DMSG の `segh` から読んだ。値が0の参照時間長でも時刻指定のフラグ1が立つ。TimeSig はゼロを含む全6件のファイルで4/4、1拍4グリッド。ゼロの `sgdl/segd` 内のオフセット16の倍精度値は正の無限大、非ゼロ5件では0.03125だった。

| Segment | 確定した値 | 音楽長（クロック） | 参照時間長（100 ns単位） | 時刻指定 |
| --- | --- | ---: | ---: | ---: |
| [MeasureMin](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/030-MeasureMin.sgp) | 1小節 | 3,072 | 0 | 0 |
| [MeasureMax](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/043-MeasureMax.sgp) | 999小節 | 3,068,928 | 0 | 0 |
| [ClockPositive](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/063-clock-positive-ClockPositive.sgp) | 0:03.250 | 4,992 | 32,500,000 | 1 |
| [NamedPair](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/077-NamedPair.sgp) | Length を Esc、既定20小節 | 61,440 | 0 | 0 |
| [ClockMax](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/085-maxclock-ClockMax.sgp) | 999:59.999 | 92,159,998 | 599,999,990,000 | 1 |
| [ClockZero](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/103-ClockZero.sgp) | 0:00.000 | 0 | 0 | 1 |

[固定した LengthCreate Project](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/087-LengthCreate.pro) · [固定した LengthZero Project](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/105-LengthZero.pro) · [NamedPair の Style](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/saved/075-NamedPair.stp) · [保存値の読み取りコード](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/audit.py)

![すべて0でも Clocktime の右は1 Measure。ミリ秒の下向きで0を保つ](figures/seg-create-length-41-clock-zero.jpg)

![ゼロ確定後。TimeSig のトラック名はあるが小節目盛りと4/4の表示は空](figures/seg-create-length-42-clock-zero-saved.jpg)

![再読込後の ClockZero Segment Properties は Length 0:00:000](figures/seg-create-length-43-zero-readback.jpg)

![上限時刻を確定した Timeline の先頭。小節目盛りと4/4が描かれる](figures/seg-create-length-44-clock-max-saved.jpg)

![ClockMax を再読込した Properties。Length 999:59:999](figures/seg-create-length-45-max-readback.jpg)

### Project 閉鎖時の異常終了と追試

同一プロセスで `ClockZero` の再読込と Project 閉鎖を終えた後、 `LengthCreate` を開き直し `ClockMax` を表示した。上限を F11 で確認し Properties を × で閉じ、File → Close Project LengthCreate を選んだ。子ウィンドウは閉じ、Tree には Project 行と他のファイルの行が残った。その直後に原版コピーが異常終了した。Windows の Application Error に13:42:14と13:42:18（日本時間）、PID 18660、`ntdll.dll`、オフセット `0x0004f3c9`、コード `0xc0000005` と `0xc000041d` が記録された。 [異常終了時のイベント](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/after-upper-close-events.json)

Producer のプロセスが0件になったことを確認後、同じ EXE を1件起動した。固定した非ゼロの Project と6ファイルから別の作業コピーを用意し、そのプロセスでは `ClockMax` だけの子を開いた。Add New Tracks の Cancel、F11、Properties の ×、File → Close Project を繰り返したところ、Tree は空になり本体は応答を続けた。再起動後の追加の異常終了イベントは0件だった。最初の異常終了の発生条件は切り分けが残る。6件の保存済み Segment は、各 Project の操作後のファイルとも SHA-256 が一致した。最後に View の必要4項目を確認し、Project を閉じた状態で1プロセスを残した。 [再起動後のイベント](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/after-restart-events.json) · [最終プロセス](../../../work/original-gui/SEG-01-create-length/20261115T043133807Z/final-process.json)

![最初の閉鎖試行。子は閉じたが Tree に Project 行と残りのファイルが表示されている](figures/seg-create-length-46-before-crash.jpg)

![別プロセスと固定素材でも上限時刻を読み戻した Properties](figures/seg-create-length-47-max-recheck.jpg)

![別プロセスで同じ手順を実行後。Tree が空になり通常の作業領域へ戻る](figures/seg-create-length-48-recheck-closed.jpg)

![調査終了時の View。4項目だけにチェック](figures/seg-create-length-49-final-view.jpg)

1小節・999小節の横表示を追試した際、TimeSig・Chord・Band がある MeasureMax の読込中に原版コピーが異常終了した。TimeSig のみの新規ファイルで横スクロールとズームを検証した。 [読込時の障害と横表示の比較](seg-03-horizontal-viewport.md)
