# UI01 Project Tree の幅、移動、浮動と再固定

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900 の専用作業コピー。PID 23740、別起動は PID 17148。表示96 DPI、1280×800 px、本体と Segment を最大化。基準撮影は1280×752 px。Project `ToolbarDock` のフォルダー行、`DockSegment.sgp` のファイル行、子の論理 Segment `Target` を展開し、そのエディターを開いた。座標は本体画像の原点からの物理 px。最大化中は画面座標と一致した。青い光と大きな黒い矢印は操作ツールの表示。 [重点調査計画](focused-investigation-plan.md#5-project-tree-の幅移動浮動と再固定) · [実行記録](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/run.json) · [固定入力](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/fixture.json) · [撮影と画像対応](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/published-figures.json)

## 左固定の幅とカーソル

初期の外側の仕切り付近は x182、Timeline の時刻0は x274。仕切り (178, 355) → (328, 355) で境界は x≈328、時刻0は x≈420。左へ強く引くと境界は x≈31 に留まり、フォルダーの展開印だけが見える。右に引いた上限では境界 x≈1246。Timeline は右に約34 px残り、トラックの名前領域の一部が見えた。各上限・下限では同方向へもう一度引いて、配置が進まないことを確認した。

仕切りで採取した独自カーソルは縦線を挟む左右方向の矢印。例として左固定幅約342 pxの試行で (337, 553) を押すとこの形に変わり、ドラッグ時も捕捉サンプルに現れた。その近傍の Tree 内 (326, 553) とエディター側 (344, 553) では標準 `Arrow`。左端の仕切りのクリックだけで、仕切りが数 px移った回もあった。 [全試行の座標](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/operations.jsonl) · [カーソルと捕捉](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/audit.json)

![基準。左側に Tree、子エディターの左端はほぼ x182](figures/project-tree-focus-01-left-default.jpg)
![仕切りを右へ寄せて Tree を広げた](figures/project-tree-focus-02-left-wide.jpg)
![最小側では展開印だけが見える](figures/project-tree-focus-03-left-minimum.jpg)
![最大側ではエディターは右に細く残った](figures/project-tree-focus-04-left-maximum.jpg)
![仕切りで採取した実カーソル](figures/project-tree-focus-24-splitter-cursor.png)

## 浮動から右固定、右側の仕切り

幅を基準付近に戻し、上端の細い枠 (91, 106) → (642, 290) で、タイトル `Project Tree` と × のある浮動窓になった。左上 (550, 258)、寸法183×304 px。三段に展開した行と Target の選択表示を保ち、エディターの時刻0は x≈93 へ移った。左固定からこの上端を使って右へ直接引く比較でも右固定にできた。

浮動窓のタイトルの同じ相対位置 (70, 16) を持ち、y274で右へ。x1115 および x1160 で放すと浮動のまま（後者の左上 (1090, 258)、右端 x1273）。x1173 で放すと右固定になり、仕切りは x≈1097、Tree 幅は約183 px。右固定では内側の左仕切り (1101, 379) → (936, 379) で Tree が約343 pxまで広がった。この仕切りのカーソル画像は左固定側と同じ。右側のパネル内 (1274, 379) から左へ引いた対照では幅は同じだった。

![左の上端から文書の中央へ引くと浮動する](figures/project-tree-focus-05-float-center.jpg)
![浮動窓単体。フォルダー、ファイル、論理 Segment の展開を保つ](figures/project-tree-focus-06-float-detail.jpg)
![x1160 で放すと浮動窓の右端が x1273 に来る](figures/project-tree-focus-07-right-approach.jpg)
![x1173 で放して右辺に固定](figures/project-tree-focus-08-right-dock.jpg)
![右固定の左仕切りを左に引くと幅が広がる](figures/project-tree-focus-09-right-wide.jpg)
![左固定の上端から一回で右辺に固定した対照](figures/project-tree-focus-16-left-to-right.jpg)

## 右からの取り外しと左への復帰

右固定では Tree 内の空白 (1000, 248) と、上端近くの (1006, 104／106／109／111) から引いた回で右側に残った。外側ベベル (1277, 202) → (790, 283) では、343×304 pxの浮動窓になった。内部の幅を広げた分が浮動窓にも反映された。つかみ位置のカーソルは標準の `Arrow`。

浮動のタイトル (526, 175) → (526, 54) は上側の文書に重なる浮動窓。さらに y699 へ運んでも浮動し、デスクトップの下にはみ出して採取できた高さは117 pxだった。下端付近のタイトルから x88・y275 へ移すと左上 (13, 259) の浮動。相対 (75, 16) の同じ箇所を x68・y275 まで引くと左へ固定され、広い幅を保った。別プロセスで右側から左へ直接引く回でも左固定を確認した。

![右固定の内枠上端を引いた対照では右側に残った](figures/project-tree-focus-10-right-top-trial.jpg)
![右端の外枠から引くと中央で浮動](figures/project-tree-focus-11-right-bevel-release.jpg)
![画面の上辺付近へ運んだ浮動 Tree](figures/project-tree-focus-12-float-at-top.jpg)
![下辺へ運んだ Tree。窓は下へはみ出す](figures/project-tree-focus-13-float-at-bottom.jpg)
![x88 で放した左手前。浮動窓の左が x13 にある](figures/project-tree-focus-14-left-approach.jpg)
![x68 で放すと左に固定された](figures/project-tree-focus-15-left-redock.jpg)
![別起動後に右辺の外枠から一度に左へ戻した](figures/project-tree-focus-21-right-to-left.jpg)

## View、別起動と復元

右固定を作り直したときの幅は約339 px。Shift+F11 で Tree を隠すと Timeline が横に広がった。View → Project Tree で同じ右位置と幅に戻り、展開した行も保った。Project を閉じて File の Exit で終了し、INI を固定して別プロセスで起動した。空の Tree が右に復元され、最近の `ToolbarDock` から Target を開いても右のまま。 `[ProjectTree]` の `DockWidth` は初期185、右固定後341。画像中の境界との小さな差には周囲の枠が含まれる。

左固定、初期幅付近へ戻し、View の4項目を確認した。試験コピーを閉じた後の初回の INI コピーには終了時の書き出しが重なり、ウィンドウがなくなったことを再確認して初期 INI を写し直した。復元後の SHA-256 は初期と一致した。固定入力と作業 `DockSegment.sgp` は同じハッシュ。作業 `ToolbarDock.pro` のハッシュは変わった。この回の前に開いていた調査セッションを前面へ戻した。 [右固定の INI](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/after-custom-exit.ini) · [INI 復元の確認](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/ini-restore-confirmed.json) · [ハッシュとウィンドウ座標](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/audit.json) · [終了時の既存セッション](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/captures/52-existing-research-returned.jpg)

![Shift+F11 後。右側の Tree が消えた](figures/project-tree-focus-17-view-hidden.jpg)
![View で再表示すると同じ右側の幅に戻る](figures/project-tree-focus-18-view-shown.jpg)
![別起動直後の右に固定された空の Tree](figures/project-tree-focus-19-cold-start-right.jpg)
![同じ Project を開き直しても右固定が続く](figures/project-tree-focus-20-reopened-right.jpg)
![左固定と幅を初期付近に戻した](figures/project-tree-focus-22-left-restored.jpg)
![復元時の View に4項目のチェック](figures/project-tree-focus-23-restored-view.jpg)

右と左に再固定した2試行で要求途中の画像も取得した。記録された画像はどちらも解放後の配置。[途中撮影の要求と完了の時刻](../../../work/original-gui/UI01-project-tree-docking/20261116T0747165463274Z/probe-times.jsonl)

## 仕切りと再固定の途中

専用コピーで `ToolbarDock` の `Target` を開き、1280×752 px の全景と各読み取り前後のマウス捕捉状態を採取した。開始時は左固定、仕切りは x≈182、Timeline の時刻0は x274。ここで使う座標は本体画像とデスクトップの両方で共通。 [入力と採取条件](../../../work/original-gui/UI01-live-drag-frames/20261116T084009272Z/run.json) · [原本と掲載画像の SHA-256](../../../work/original-gui/UI01-live-drag-frames/20261116T084009272Z/published-figures.json)

仕切り (178, 355) を押すと、x177–180 に4 px幅の点描線が出た。(328, 355) に移すと線だけが x327–330 へ移動した。点描線が出ている間は Tree と Timeline の境界が x≈182 のまま。解放後に境界が x≈328、時刻0が x420 へ移り、点描線が消えた。同じ方法で左へ戻す方向でも点描線を採取した。

![仕切りを押すと境界の近くに縦の点描線が出る](figures/project-tree-focus-25-splitter-pressed.png)

![横へドラッグ中。点描線は x327–330、Tree と Timeline の幅は開始時のまま](figures/project-tree-focus-26-splitter-dragging.png)

![解放後。点描線が消え、境界と Timeline が移る](figures/project-tree-focus-27-splitter-released.png)

左右で、浮動窓のタイトルの左から70 px・上から16 pxをつかんだ。右側は (1160, 274) で放すと浮動窓の左上が (1090, 258) に移り、同じタイトルの部分を (1173, 274) へ引くと右固定になった。左側は (88, 275) の解放で左上 (18, 259) の浮動窓、(68, 275) の解放で左固定。両方向とも固定範囲に入った時点での捕捉を確認した。固定が成立する入力でも捕捉中の窓は元の浮動座標に見え、仕切りの点描線に相当する仮枠は採取フレームに現れなかった。青い光と大きな矢印は自動操作ツールの表示。 [左右の操作と全景](../../../work/original-gui/UI01-live-drag-frames/20261116T084009272Z/run.json)

![右固定の直前。捕捉中は右端近くの浮動窓を表示](figures/project-tree-focus-28-right-before-release.png)

![左固定の直前。捕捉中は左端近くの浮動窓を表示](figures/project-tree-focus-29-left-before-release.png)

最後は左配置、幅約182 px、`Target` の選択に復帰した。専用コピー終了時にアプリが作業用 `.pro` を書き換えたため、そのファイルを採取し、作業用 `.pro` と INI を初期ハッシュへ復元した。前後の `.sgp` は同じ SHA-256。 [終了後のハッシュ](../../../work/original-gui/UI01-live-drag-frames/20261116T084009272Z/restored.json)
