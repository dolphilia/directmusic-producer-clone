# UI01 Standard と Transport のドッキング追試

2026-11-16（日本時間）。原版 DirectMusic Producer 5.3.0.900、表示96 DPI、ディスプレイ1280×800 px。最大化画像1280×752 px。既存の [ToolbarDock 試験](ui-01-toolbar-docking.md) の入力を複製し、`DockSegment.sgp` の `Target` を最大化した。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。座標は指定がなければ本体画像内の物理 px。最大化中は本体画像の原点が画面の (0, 0) と一致した。大きな矢印と青い光は操作ツールの表示。 [重点調査計画](focused-investigation-plan.md#4-ツールバーの移動浮動と再固定) · [実行記録](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/run.json) · [入力とハッシュ](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/fixture.json) · [掲載画像と原本](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/published-figures.json)

既存セッションの終了操作は、自動承認レビューが未保存状態の確認不足を理由に止めた。この回は別のディレクトリに同じ EXE とコンポーネントを複製し、専用の INI と Project で観測した。既存セッションは動作を続け、試験コピーの終了・再起動は空の状態で行った。 [既存のウィンドウ](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/prior-windows.json) · [再起動前の試験コピー終了](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/exit-confirmed.json)

## 上の一段、左右順と間隔

開始時は上辺で Standard、Transport の順に二段。タイムラインの上端は y105。Standard のバー外の空白 (315, 57) から (514, 220) に引いた対照には移動やマウス捕捉が現れなかった。次の操作は開始時と同じ配置から行った。

| 入力 | 操作後 |
| --- | --- |
| 下段 Transport の Tempo 欄左の細い余白 (267, 87) → (520, 58) | 上で Standard・Transport の横一列。Transport 左端 x≈253、間隔約32 px、Timeline 上端 y75 |
| Transport の同じ余白 (520, 58) → (490, 58) | 横一列のまま Transport 左端が x≈223。間隔は約2 px |
| Standard の末尾の枠 (217, 57) → (849, 58) | 横一列で Transport・Standard の順。左からそれぞれ x≈221、x≈628 |
| Standard を (849, 58) → (849, 90) | 上辺直下にタイトル付きの浮動 Standard。実際の左上 (631, 46) |

下辺への移動や本体の狭幅試験の後に、見た目を初期の二段へ戻して同じ (267, 87) → (520, 58) を試すと、Transport は上辺の二段目にとどまり、x≈252 へずれた。試行11で横一列、試行45で二段。見た目が近い開始状態から結果が分かれることを記録した。 [試行11と45の始点・終点](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/operations.jsonl)

![基準。上に二段のツールバーがあり Timeline は y105 から](figures/toolbar-focus-01-baseline.jpg)
![Standard の外側にある余白から引いた後](figures/toolbar-focus-02-outer-space.jpg)
![Transport を Standard の右へ移すと上辺で横一列になった](figures/toolbar-focus-03-top-same-row.jpg)
![横一列のまま間隔を縮めた](figures/toolbar-focus-04-top-gap-narrow.jpg)
![同じ一段で左右順を入れ替えた](figures/toolbar-focus-05-top-reverse.jpg)
![一連の配置変更後に同じ座標で引くと、横にずれた二段になった](figures/toolbar-focus-22-same-target-after-history.jpg)

## 浮動窓と固定への戻し方

Standard を浮動化しタイトル (689, 61) → (820, 292) で文書中央へ運んだ。独立したタイトルと × を持つ 222×60 px の窓で、バーは横一列。タイトル上の相対位置 (58, 15) を持ったまま x820、y90、次いで y74 まで近づけると浮動のまま。続けて y68 で放すとタイトルが消え、上辺の第2段、画面 x≈761 に固定された。Timeline の上端は y75 から y105 へ動いた。

![文書の中央へ運んだ Standard](figures/toolbar-focus-06-standard-float.jpg)
![Standard の浮動窓単体](figures/toolbar-focus-07-float-standard-detail.jpg)
![タイトルのつかみ位置を y74 まで寄せても浮動の画面](figures/toolbar-focus-08-above-not-docked.jpg)
![y68 で放すと上辺の二段目に固定](figures/toolbar-focus-09-upper-redock.jpg)

Standard の右枠 (979, 87) → (626, 721) で Status Bar のすぐ上に固定した。Transport (489, 57) → (267, 716) で下辺の同じ段の左に置き、Standard (626, 716) → (718, 716) で隙間を広げた。Standard の左端は約408→500。上にバーがない条件で Timeline の上端は y45。

下段の Transport (267, 716) → (673, 339) で `Transport Controls` の浮動窓になった。405×60 pxで対象選択、再生・録音、Tempo、倍率が残る。右寄りの文書上へ引いた回も浮動（左上 (830, 283)）。タイトルをダブルクリックすると直前の固定関係（下辺で Transport が上段、Standard が下段）へ戻った。

タイトルの相対位置 (55, 16) をつかみ、x462 で y646、y663 と動かすと浮動が続いた。y663 では浮動窓の下部が固定 Standard の段に重なる。y674 で放した回は Transport が下辺の上段に固定され、下の Standard と二段になった。これらの座標はバーの幅、つかみ位置、既存のバー配置が同じ条件での目安。 [画面と浮動窓の座標](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/audit.json)

![Standard は Status Bar 直上、Transport は上辺](figures/toolbar-focus-10-standard-bottom.jpg)
![下辺で二本が同じ段](figures/toolbar-focus-11-bottom-same-row.jpg)
![Standard を下辺のまま右に離した](figures/toolbar-focus-12-bottom-gap.jpg)
![文書上で Transport Controls が独立した窓になる](figures/toolbar-focus-13-transport-float.jpg)
![Transport の浮動窓単体](figures/toolbar-focus-14-float-transport-detail.jpg)
![y663 では浮動窓の下端が下段に重なる](figures/toolbar-focus-15-near-bottom-float.jpg)
![y674 で放すと下辺で Transport と Standard が二段になる](figures/toolbar-focus-16-bottom-redock.jpg)
![右辺寄りの文書上でも Transport は浮動](figures/toolbar-focus-17-float-right.jpg)
![タイトルをダブルクリックして下辺の二段へ戻した](figures/toolbar-focus-18-double-click-redocks.jpg)

## 幅と保持

下辺で Transport、Standard を横一列にし、通常サイズへ戻した。幅946 pxでは両方のボタンが見え、Status Bar 右下のグリップで544 pxに絞ると一列のまま Standard の右側が見切れた。さらにシステムメニューのサイズ変更で幅324 pxにすると二段になった。最大化しても二段は残った。 [画面寸法と保存時の配置](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/audit.json)

上辺で左にずらした Transport（x252、1段目）と、右にずらした Standard（x657、2段目）を用意し、View の Standard Toolbar をオフ・オン。Standard は同じ段と横位置へ戻り、Timeline 上端は y105 → y75 → y105。File → Close Project で作業コピーを閉じ、File の Close Project が無効な画面から終了。別 PID 20232 で立ち上げ直して、上辺の二段とオフセットが復元された。ローカル INI の `XPos` でも Transport=252、Standard=657 を照合した。終了後に専用 INI を初期値に戻し、初期と復元後の SHA-256 が一致した。固定入力と閉鎖後の作業 `DockSegment.sgp` は同じハッシュ。作業 `ToolbarDock.pro` のハッシュは変わった。 [配置の保存](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/after-custom-exit.ini) · [起動前の INI](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/initial.ini) · [ファイルの照合](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/audit.json)

![946 px では下段の両方が見える](figures/toolbar-focus-19-width-946.jpg)
![544 px で Standard の右側が見切れた](figures/toolbar-focus-20-width-544.jpg)
![324 px で Standard がもう一段に移った](figures/toolbar-focus-21-width-324-wrap.jpg)
![View で Standard を隠した状態](figures/toolbar-focus-23-standard-hidden.jpg)
![再表示で Standard の段と横位置が戻った](figures/toolbar-focus-24-standard-shown.jpg)
![別起動後の空の本体。設定した二段と横のずれを保つ](figures/toolbar-focus-25-restarted.jpg)

ネイティブの採取ではグリップ、タイトル、ドラッグ中に標準 `Arrow` が出た。独立した窓へのドラッグでマウス捕捉と座標の遷移を記録した。ドラッグ要求の途中で本体画像を取りにいった2試行の画像はいずれも確定後の表示だった。[カーソルの採取値](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/audit.json) · [途中撮影の要求・応答時刻](../../../work/original-gui/UI01-toolbar-docking-followup/20261116T0747165463274Z/probe-times.jsonl)

## 押下・ドラッグ・解放の追試

専用コピーで `DockSegment.sgp` の `Target` を開き、1280×752 px の全景を短周期で採取した。画像取得の直前・直後が同じマウス捕捉ウィンドウ ID のものを選んだ。図の青い光と大きな矢印は自動操作ツールの表示。表の座標は `GetCursorInfo` で照合した本体座標兼デスクトップ座標。 [入力と採取条件](../../../work/original-gui/UI01-live-drag-frames/20261116T084009272Z/run.json) · [原本と掲載画像の SHA-256](../../../work/original-gui/UI01-live-drag-frames/20261116T084009272Z/published-figures.json)

| 操作 (x, y) | 捕捉中の表示 | 解放後 |
| --- | --- | --- |
| 下辺の Standard の末尾 (621, 716) を押下、同じ位置で解放 | Standard の表示位置とボタンの見た目を維持 | 配置を維持 |
| 上辺の Standard の末尾 (217, 57) → 中央 (600, 286) | 旧位置の Standard と Transport を表示 | 文書上に Standard のタイトル付き浮動窓 |
| 浮動 Standard のタイトル (440, 258) → (820, 74) → (820, 68) | 最後の試行の捕捉中は、左上 (762, 59) の浮動窓を表示 | y74 では浮動。y68 で上辺二段目、左端 x≈761 |
| 下に Standard がある状態で浮動 Transport のタイトル (462, 311) → (462, 663) → (462, 674) | 最後の試行の捕捉中は、左上 (407, 647) の浮動窓を表示 | y663 では浮動。y674 で下辺の Standard の上に固定 |

捕捉中の採取フレームで、固定先を示す独立した仮枠は見えなかった。画面上のバーの移動、タイトルの消失、Timeline の占有領域の変化は解放後に確認した。下辺の対照では、固定 Standard の末尾 (980, 88) から (217, 716) に解放すると左下で浮動し、そのタイトル (58, 688) から (463, 708) に解放すると下辺に固定した。終了前に Standard と Transport を上辺の二段に戻した。専用コピー終了後に開始時の INI を復元した。 [採取ログと始点・終点](../../../work/original-gui/UI01-live-drag-frames/20261116T084009272Z/run.json) · [設定と試験入力の復元](../../../work/original-gui/UI01-live-drag-frames/20261116T084009272Z/restored.json)

![Standard の末尾を押下した全景。下段の配置を保持](figures/toolbar-focus-26-standard-grip-pressed.png)

![Standard を中央へ向けてドラッグ中。Standard はまだ上端](figures/toolbar-focus-27-standard-dragging.png)

![Standard が上に固定される前。捕捉中はタイトル付きの浮動窓](figures/toolbar-focus-28-upper-before-release.png)

![Transport が下に固定される前。捕捉中は下辺と重なる浮動窓](figures/toolbar-focus-29-lower-before-release.png)

![解放後。下部で Transport、Standard の二段に固定](figures/toolbar-focus-30-lower-released.jpg)
