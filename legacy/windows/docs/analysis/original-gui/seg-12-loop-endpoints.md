# SEG-12　ループ端点のルーラー操作、確定と別起動での再表示

2026-11-16（日本時間）。Windows 11、100%、DirectMusic Producer 5.3.0.900 の原版コピー。親と Segment 子ウィンドウを最大化し、本体の撮影は1280 × 752 px、Properties は391 × 200 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。停止中、Transport は `x 50%`。大きな黒い矢印と青い光は撮影ツールの表示。掲載36枚。 [調査計画](README.md) · [従来のループ調査](seg-12-loop-boundary.md) · [画像と元画像のハッシュ](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/published-figures.json)

## 素材

- **拍子が変わる素材**は保存済みの `finite-music-loop.sgp` を複製。20小節、48,384クロック。4/4・各拍4グリッドから、第4小節の先頭（9,216クロック）で6/8・各拍3グリッドへ移る。Repeat 1、Start at と Loop Start は第2小節の先頭。Loop End は4:3:1:0。音楽時刻の端点は3,072〜9,984クロック。
- **4/4だけの素材**は4小節、12,288クロック、各拍4グリッド、120 BPM。Repeat 2、Start at は先頭。初期の Loop Start と End は2:1:1:0〜4:1:1:0。時計時刻の試行にもこの素材を使った。
- 以下の音楽時刻の表記は **小節:拍:グリッド:Tick**。ルーラー操作の座標は本体画像を基準とする。Loop タブは Tree の論理ノード `Segment1` のアイコンを選んで F11 を押し、`Loop` を選んだ。変更前の名前編集欄が出た場合は Esc で閉じた。 [素材のハッシュと拍子](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/fixture.json) · [素材の複製手順](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/prepare.py)

![停止中の拍子が変わる素材。小節2と4を表示した基準画面](figures/seg-loop-endpoints-01-bars-baseline.jpg)

![Repeat 1、音楽時刻の Loop Start 2:1:1:0 と Loop End 4:3:1:0](figures/seg-loop-endpoints-02-loop-baseline.jpg)

## ルーラーの位置線と範囲選択

基準の左端は x274、Loop Start は x424（第2小節）、Loop End は x762 付近（第4小節第3拍）。小節ルーラーの始点を1回クリックすると、縦の位置線がそこへ動き、Status Bar の Offset は `00:00:02.000`。x424→480 と x762→801 をドラッグすると、ルーラーに濃紺の選択範囲ができた。終点付近で開いた右クリックメニューでは `Realtime Display`、`Snap To`、トラックの追加・削除、横ズームが表示された。この範囲で専用のループ端点ハンドルは確認できなかった。

![小節2の境界をクリックし、位置線と Offset が更新された状態](figures/seg-loop-endpoints-03-start-click.jpg)

![小節ルーラーの始点を右へドラッグ。ルーラーが濃紺になった範囲](figures/seg-loop-endpoints-04-drag-start.jpg)

![小節ルーラーの終点を右へドラッグした選択範囲](figures/seg-loop-endpoints-05-drag-end.jpg)

![終点付近の右クリックメニュー](figures/seg-loop-endpoints-06-ruler-menu.jpg)

ルーラー左の時計ボタン (263, 115) を押し、時計と小節の両段を表示。上段の (424, 114) → (480, 114) をドラッグすると濃紺は両段にまたがった。音符ボタン (263, 131) で小節表示を隠し、(762, 115) → (801, 115) をドラッグしても時間範囲が選択された。基準と4操作後の .sgp は **SHA-256 がすべて一致**し、Loop タブは2:1:1:0〜4:3:1:0。ルーラー付近に絞った左ボタンの押下サンプル88件（うち Producer が捕捉している52件）で、Windows は標準の `Arrow` を報告した。 [操作前の .sgp](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/09-ruler-before.sgp) · [時計だけを表示した操作後](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/15-ruler-clock-end.sgp) · [カーソルのサンプル](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/captures/cursor-ruler/samples.csv)

![小節と時計を表示。上段からのドラッグで色が両段に付く](figures/seg-loop-endpoints-07-show-both.jpg)

![時計だけを表示したルーラーで終点付近からドラッグ](figures/seg-loop-endpoints-08-clock-only.jpg)

![ルーラー操作後も Loop の端点は2:1:1:0と4:3:1:0](figures/seg-loop-endpoints-09-loop-after-rulers.jpg)

4/4だけの素材でも、**Clock Time Looping** をオン、Repeat 2、2000〜6000 ms のときに、時計ルーラーの `02`（x424）と `06`（x724）をそれぞれ右へドラッグした。選択は同じ濃紺で、アプリの Offset は2秒と6秒。直前・各操作後の3ファイルで `segh` は一致した。 [時計ループでの操作前](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/43-clock-ruler-before.sgp) · [2秒からの操作後](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/45-active-clock-start.sgp) · [6秒からの操作後](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/46-active-clock-end.sgp)

![時計時刻のループを有効にして時計と小節のルーラーを表示した画面](figures/seg-loop-endpoints-30-clock-active-ruler.jpg)

![時計時刻ループの始点と同じ02秒の位置から右へドラッグ](figures/seg-loop-endpoints-31-clock-active-start.jpg)

![時計時刻ループの終点と同じ06秒の位置から右へドラッグ](figures/seg-loop-endpoints-32-clock-active-end.jpg)

## 音楽時刻の入力値と、確定後に変わる表示

数字欄をクリックし、Home と Shift+End で既存の数値を選び、打ち直して Tab で隣の欄へ移した。最初に Ctrl+A で置換を試した回は、小節欄に既存の `4` と新しい `1` が連結して `41` になった。Tab 後は素材の末端の21:1:1:0、保存された終点は48,384クロックだった。Ctrl+Z で元の端点に戻し、以降は入力欄で数字を確認してから Tab を押した。 [41 の確定後の保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/05-typed-41-over-length.sgp)

![最初の入力で小節欄が41になった状態](figures/seg-loop-endpoints-10-large-end-pending.jpg)

![Tab で末尾の21:1:1:0に補正された終点](figures/seg-loop-endpoints-11-large-end-committed.jpg)

| 操作 | Tab 直後の始点〜終点 | 保存した始点〜終点（クロック） | 再表示 |
| --- | --- | --- | --- |
| 4:3:1:0 の終点で小節だけを **1** に変更 | 1:2:4:191〜1:3:1:0 | **1,727〜1,536** | 同じエディターで閉じて開き直した場合、別起動の場合とも **1:3:1:191〜1:3:1:0** |
| 終点の拍を1にしてから小節を **2** に変更し、元の始点と一致させる | 1:4:4:191〜2:1:1:0 | **3,071〜3,072** | 同じエディターでの再表示と別起動後とも一致 |
| 4:3:1:0 の終点を残して始点の小節を **5** へ変更 | 5:1:1:0〜5:1:1:1 | **11,520〜11,521** | 別起動後とも一致 |
| `Reset Loop to Entire Segment` | 1:1:1:0〜21:1:1:0 | **0〜48,384** | 同じエディターを開き直しても同じ。Repeat 1 と Start at 3,072 を保持 |

最初の行では、直後の始点 `1:2:4:191` を4/4・各拍4グリッドで換算すると **1,535** クロック。保存値 **1,727** より192クロック手前に表示された。再表示の `1:3:1:191` は保存値1,727に一致し、その値は終点1,536より191クロック後ろにある。新たに保存した .sgp は過去の `clamped-music-loop.sgp` とバイト単位で一致。別起動で再保存しても `segh` は同じで、この再保存で変わったデザインチャンクは `sgdl/segd` だった。Segment タブの Start at は2:1:1:0 のまま。 [逆順の保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/07-fresh-reverse.sgp) · [別起動で再保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/22-cold-fresh-resave.sgp) · [表示値の換算](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/audit.json)

![終点小節に1を置いた確定前。始点はまだ2:1:1:0](figures/seg-loop-endpoints-12-reverse-pending.jpg)

![Tab 直後。始点は1:2:4:191、終点は1:3:1:0](figures/seg-loop-endpoints-13-reverse-committed.jpg)

![同じエディターで Properties を開き直すと始点は1:3:1:191](figures/seg-loop-endpoints-14-reverse-reopened.jpg)

![元の .sgp と同じバイト列を別プロセスで開いた Loop タブ](figures/seg-loop-endpoints-15-reverse-cold.jpg)

![別起動後の Segment タブ。Start at は2:1:1:0](figures/seg-loop-endpoints-16-play-start-cold.jpg)

![同一点の確定前。両端が2:1:1:0](figures/seg-loop-endpoints-17-equal-pending.jpg)

![同一点の確定直後。始点だけが前の小節の末尾へ移る](figures/seg-loop-endpoints-18-equal-committed.jpg)

![別起動後も1クロック幅の音楽時刻範囲が残る](figures/seg-loop-endpoints-19-equal-cold.jpg)

![第5小節の始点を入れた確定前。終点はまだ第4小節](figures/seg-loop-endpoints-20-late-start-pending.jpg)

![Tab 後。終点を新しい始点の1クロック後ろへ移す](figures/seg-loop-endpoints-21-late-start-committed.jpg)

![別起動後も第5小節の1クロック幅を表示](figures/seg-loop-endpoints-22-late-start-cold.jpg)

![音楽時刻の Reset。第1小節の先頭から第20小節の末端へ戻る](figures/seg-loop-endpoints-23-reset-music.jpg)

4/4だけの素材でも、終点の拍を3にしてから小節を1に変えた。Tab 直後は1:2:4:191〜1:3:1:0、保存は1,727〜1,536、開き直した Properties は1:3:1:191〜1:3:1:0。この素材には拍子の切替がなく、Repeat は2。2素材とも結果が一致した。 [4/4だけの保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/32-straight-reverse.sgp) · [同一点の別起動後の保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/40-cold-equal-resave.sgp) · [始点を後ろへ動かした別起動後の保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/41-cold-late-resave.sgp)

![4/4だけの素材も確定直後は1:2:4:191](figures/seg-loop-endpoints-24-straight-committed.jpg)

![4/4だけの素材を同じエディターで再表示すると1:3:1:191](figures/seg-loop-endpoints-25-straight-reopened.jpg)

## 時計時刻の逆順・Reset・Repeat 0

Clock Time Looping をオンにすると上段の Start と End が有効になり、音楽時刻の2行は灰色で値を表示する。End を6000、Start を2000に確定した後、End を1500にした。音楽時刻の逆順とは異なる入力欄であり、時計時刻は **2000〜1500 ms** のまま表示、保存、別起動で再表示された。`segh` のフラグは2、参照時刻の長さは0、参照ループ端点は20,000,000〜15,000,000（100 ns単位）。この逆順の素材は停止中に検証した。 [時計時刻の有効範囲](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/36-clock-valid.sgp) · [時計時刻の逆順の保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/37-clock-reverse.sgp) · [別起動での再保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/42-cold-clock-resave.sgp)

![時計時刻の入力欄を有効にした2000〜6000 ms](figures/seg-loop-endpoints-26-clock-normal.jpg)

![End を1500 msに変更した直後。Start は2000 ms](figures/seg-loop-endpoints-27-clock-reverse.jpg)

![別起動後も2000〜1500 ms](figures/seg-loop-endpoints-28-clock-reverse-cold.jpg)

この素材で `Reset Loop to Entire Segment` を押すと、灰色の音楽時刻が1:1:1:0〜5:1:1:0に変わり、保存値は0〜12,288。時計時刻の2000〜1500 msは表示も保存値も同じだった。Endを再び6000にした別起動の素材でRepeatを0にすると、Reset と両方の範囲欄が無効。灰色の音楽時刻は両端とも1:1:1:0（保存では0〜0）、灰色の時計時刻は2000〜6000 msを保持し、Clock Time Looping のチェックも残った。この Reset の時計時刻側の結果は、音楽時刻で長さを指定した4小節の素材で得た。 [Clock Time Looping オンで Reset 後](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/38-clock-reset.sgp) · [Repeat 0 の保存](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/saved/48-clock-repeat-zero.sgp)

![Clock Time Looping オンで Reset 後。灰色の音楽時刻だけが全長に戻る](figures/seg-loop-endpoints-29-clock-reset.jpg)

![Repeat 0。2つの範囲と Reset が無効になり、時計時刻の値とチェックは残る](figures/seg-loop-endpoints-33-clock-repeat-zero.jpg)

## 読込中の異常終了と調査後の状態

拍子が変わる素材でルーラー試行を終えて Project を閉じ、同じプロセスで、同じ入力から作った次の Project の Segment1 を開いた回に、白い子領域が出て異常終了した。Windows のイベント1000では 2026-11-16 14:50:51、PID 11748、`SEGMEN~1.OCX`、例外 `0xc0000005`、オフセット `0x0002b8a5`。後続イベントでは同じプロセス、同じオフセットに `0xc000041d`。その後 Producer が0件であることを確認。同じ入力ファイルから別起動すると通常のエディターが開き、同一点の試行を完了できた。異常終了はこの順序での1回の観測。 [白い画面時の取得記録](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/captures/18-equal-recover.json) · [Windows イベント](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/captures/18-same-process-failure-events.json)

![同じプロセスの次の Project で出た白い子領域](figures/seg-loop-endpoints-34-white-child.jpg)

保存した22件を照合した。拍子、トラックの個々のレコード、Segment の再生開始時刻を確認した。4/4だけの素材は、同じ Tick の Pitch Bend と Expression の2レコードの順序が最初の起動時の保存で反転し、別起動後の保存で入力と同じ並びに戻った。各レコードの値は一致。 [保存構造、レコード順、16件の表示値照合](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/audit.json)

撮影のため一時的にオフにしたスクリーンキーボードは、オンと画面位置を復元した。最後は元の原版コピー1件、最大化、Project を閉鎖、`x 50%`。View は調査用4項目。 [スクリーンキーボードの復元](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/captures/50-osk-restored.json) · [最終プロセス](../../../work/original-gui/SEG-12-loop-endpoints/20261116T054331686Z/captures/50-final-processes.json)

![終了前の View メニューで調査用4項目を確認](figures/seg-loop-endpoints-35-restored-view.jpg)

![Project を閉じた状態。元の原版コピーを最大化し、スクリーンキーボードを復元](figures/seg-loop-endpoints-36-restored-idle.jpg)
