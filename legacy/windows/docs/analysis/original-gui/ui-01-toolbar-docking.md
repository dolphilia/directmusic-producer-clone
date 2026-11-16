# UI01　ツールバーの移動・固定・狭幅での配置

[調査計画](README.md) · [View の表示切替](ui-01-view-toolbars.md) · [実行記録](../../../work/original-gui/UI01-toolbar-docking/20261115T035752164Z/run.json) · [撮影画像と操作の対応](../../../work/original-gui/UI01-toolbar-docking/20261115T035752164Z/published-figures.json) · [寸法とファイルの照合](../../../work/original-gui/UI01-toolbar-docking/20261115T035752164Z/audit.json)

## 検証状態

Windows 11 25H2（ビルド 26200.9974、96 DPI）で調査用の原版コピー `DmusGuiPatternStyle.exe` 5.3.0.900 を使用した。最大化時の本体画像は 1280 × 752 px。本体の `View` で Project Tree、Standard Toolbar、Transport Controls、Status Bar の4項目を表示した。検証中は Standard の × と View の連動を確かめる操作で Standard のみ一時的に非表示にした。

専用 Project `ToolbarDock.pro` の `DockSegment.sgp` を開いた。論理名は `Target`。Segment 子ウィンドウを最大化し、4小節、Time Sig、展開状態の Sequence、Band、Marker が見える状態で開始した。下表のドラッグ座標は指定のない限り、その時点の本体画像の左上を原点とする。浮動窓の位置と本文で「画面座標」と記した位置はデスクトップ基準。撮影は操作後で、青い円と黒い矢印は操作ツールの表示。ドラッグ中の枠や Windows のポインター形状は未観測。

![最大化した本体。上辺に Standard と Transport が2段、左に Project Tree、中央に Target の Timeline](figures/toolbar-dock-01-baseline.jpg)

本体最大化時は上辺に Standard、Transport の順に高さ約30 pxの段が並ぶ。Timeline 上端は2段で y=105、1段で y=75、上辺に両方とも置かない場合は y=45。Project Tree と Timeline の間の縦境界は、最大化中のこれらの状態で x≒182 に保たれた。Track ヘッダー右の時間軸の起点は x≒274。

## Standard Toolbar

| 操作 | 結果 |
| --- | --- |
| 本体上辺のバー外に続く空白 (315, 57) から (522, 290) へドラッグ | 上辺の Standard はその場に残る |
| 最後のボタン右の細い枠 (217, 57) から (522, 290) へドラッグ | タイトル `Standard`、右上に × がある 222 × 60 px の浮動窓になる。8個分のアイコン位置は横1段のまま。浮動窓左上の画面座標は (304, 247) |
| タイトル (355, 263) から (750, 259) へドラッグ | 小窓左上が (699, 243) へ移動する |
| 右枠を左へ107 pxドラッグ | 小窓全体が左へ107 px移動し、222 × 60 pxを保つ |
| 右下角を左へ76 px、下へ54 pxドラッグ | 小窓全体が同じ量だけ移動し、222 × 60 pxを保つ |
| 浮動窓の × をクリック | Standard が非表示になり、View の同名項目のチェックが外れる。本体と Segment は開いたまま |
| View の Standard Toolbar を再び有効にする | 同じ画面位置 (516, 297) に浮動窓が戻る |
| 戻った浮動窓のタイトルをダブルクリック | Standard が直前の固定先だった上辺の先頭段へ戻る |

![Standard のツールバー右側の空白をドラッグしても配置は変わらない](figures/toolbar-dock-02-standard-outside.jpg)

![Standard の右端から浮動化し、Timeline 上辺が上へ移動](figures/toolbar-dock-03-standard-floated.jpg)

![Standard の独立したタイトル、閉じるボタン、1段のアイコン](figures/toolbar-dock-04-standard-float-body.jpg)

![Standard をタイトルから右へ移動](figures/toolbar-dock-05-standard-moved.jpg)

![Standard の右枠を引くと全体が左へ移動](figures/toolbar-dock-06-standard-edge.jpg)

![Standard の右下角を引いた後も小窓の寸法は同じ](figures/toolbar-dock-07-standard-corner.jpg)

![浮動窓の × を押すと View の Standard Toolbar のチェックが外れる](figures/toolbar-dock-08-standard-hidden.jpg)

![View で表示し直した Standard の浮動窓](figures/toolbar-dock-09-standard-shown.jpg)

![タイトルのダブルクリックで Standard が上辺へ戻る](figures/toolbar-dock-10-standard-redocked.jpg)

### 左右端と下辺

上辺の右端 (217, 57) をつかんで (5, 330) へ引くと、浮動窓の左上は画面外の x=-213 となり、右端9 pxだけが見えた。残った枠の (6, 339) を (340, 337) へドラッグすると全体を回収できた。つかむ位置を浮動窓左端寄りに変えた試行でも、画面左端付近と Project Tree の右境界では横長の浮動を保った。浮動窓のタイトルを (1269, 325) へ引いたときも横長のまま画面右へはみ出した。左右の固定や縦形状は、この操作位置では観測できなかった。

この右端にあるタイトルの見える部分 (1122, 326) を (483, 729) へ引くと、Standard は本体下辺の Status Bar のすぐ上に固定された。ボタンは横1段のまま。Transport が上辺に残っているので Timeline の上端は y=75 となり、下端の横スクロールバーは約 y=700 まで上がった。

![右端のつかみ位置を画面左端へ引き、Standard の大半が画面外へ出た状態](figures/toolbar-dock-11-standard-offscreen.jpg)

![画面左端に残った枠を内側へドラッグして Standard を回収](figures/toolbar-dock-12-standard-recovered.jpg)

![Project Tree の右境界へ移しても Standard は浮動のまま](figures/toolbar-dock-13-standard-tree-edge.jpg)

![画面右端では Standard の右側が見切れる](figures/toolbar-dock-14-standard-right-edge.jpg)

![Standard が Status Bar の直上に固定され、Transport は上辺に残る](figures/toolbar-dock-15-standard-bottom.jpg)

## Transport Controls

Standard が下辺にある状態で、上辺の Transport 内の Tempo 入力左の細い余白 (267, 57) から (665, 255) へ引くと、タイトル `Transport Controls` と × がある 405 × 60 px の浮動窓になった。Segment 選択、再生・録音、Tempo、速度が横1段のまま並ぶ。浮動中に選択コンボボックスを開くと `DockSegment.sgp: Target` が選択候補として表示された。

右枠 (800, 253) を130 px左へ引くと小窓全体が左へ移動し、405 × 60 pxのままだった。タイトルを画面左端付近へ引くと小窓左上は (1, 301)、画面右端付近では (897, 331) になった。右側の表示幅は383 pxに切られた。左右ともこの試行では横長の浮動を保った。

![Transport が浮動し、上辺から2本ともなくなった本体](figures/toolbar-dock-16-transport-floated.jpg)

![Transport Controls のタイトルと閉じるボタン。既存のコントロールは1段](figures/toolbar-dock-17-transport-float-body.jpg)

![浮動中の Transport で選択候補を展開できる](figures/toolbar-dock-18-transport-segment-list.jpg)

![Transport の右枠を引くと小窓全体が左へ移動](figures/toolbar-dock-19-transport-frame.jpg)

![画面の左端でも Transport は横長の浮動のまま](figures/toolbar-dock-20-transport-left.jpg)

![画面の右端で Transport の右側が見切れる](figures/toolbar-dock-21-transport-right.jpg)

### 上辺・下辺と同じ段への移動

1. 右端に寄った Transport のタイトル (904, 345) を (10, 729) に引くと、下辺では Standard が上段、Transport が下段になる。
2. 下段の Transport の右端 (405, 716) を上段の Standard 左の余白 (411, 686) に引くと、左に Transport、右に Standard が下辺の同じ段に並ぶ。空いた1段分だけ Timeline の下端が広がる。
3. 下辺の Standard の右端 (658, 716) をメニュー直下 (219, 55) へ引くと、Standard だけ上辺に戻る。次に Transport を上辺へ引いた試行では、左上の Standard に対し、Transport は x≒221 から下段に並んだ。
4. 上辺の Standard の左端 (3, 67) を (628, 96) へ引くと、先頭段が Transport、下段が Standard に入れ替わった。上辺で同じ段に置く試行は今回のドロップ位置では成立せず、段が分かれたまま水平位置が変わった。

![Transport を下辺に置くと Standard の下にもう1段できる](figures/toolbar-dock-22-bottom-two-rows.jpg)

![Transport を上の段に移し、下辺で左 Transport・右 Standard の1段になる](figures/toolbar-dock-23-bottom-one-row.jpg)

![Standard は上辺、Transport は下辺](figures/toolbar-dock-24-split-top-bottom.jpg)

![Standard を上段、横にずらした Transport を下段に置いた状態](figures/toolbar-dock-25-top-two-rows-offset.jpg)

![上辺で Transport が上段、Standard が下段に入れ替わる](figures/toolbar-dock-26-top-reordered.jpg)

## 本体幅による見切れと段送り

下辺の共通段に左 Transport、右 Standard を並べた状態で、本体のタイトルバーから通常サイズへ戻した。Segment の子ウィンドウは最大化したまま。本体右枠の中央を引いた試行では幅が変わらず、Status Bar の右下隅にある斜線のグリップを水平に引くと、幅だけ変わった。幅を広げる際は `Alt+Space` → `S`（サイズ変更）→ `Right` 5回 → `Enter` で右辺を動かす手順も使った。

| 順序 | 本体画像の幅 × 高さ | 下辺での表示 |
| --- | --- | --- |
| 通常サイズに戻した直後 | 946 × 536 px | 横1段。2本とも全体が見える |
| 幅を絞る | 711 × 536 px | 横1段で2本とも全体が見える |
| さらに絞る | 608 × 536 px | 横1段。Standard が少し左に詰まり、右端の左右整列アイコンが見切れる |
| さらに絞る | 502 × 536 px | 横1段。Standard の左側のアイコンだけが見える |
| さらに絞る | 377 × 536 px | 2段。Standard は下段左へ移り、Transport 自体も `x 50%` ボタンの右側が見切れる |
| システムメニューから広げる | 421 × 536 px | 2段を保つ |
| 再最大化 | 1280 × 752 px | 2段を保つ |
| Standard の左端 (3, 724) を (411, 690) へ引き、1段に戻してから通常サイズへ | 421 × 536 px | 横1段を保ち、Transport の右に Standard の左端がわずかに見える |
| この配置で幅を絞る | 407 × 536 px | Standard が下段へ移る |

幅421 pxでは、段送りの後に広げた場合は2段、横1段を作り直した場合は1段だった。下辺の1段から2段へ移る幅は、後半の配置では421 pxと407 pxの間で観測した。境目の1 px単位の測定は行っていない。

![幅946 pxの通常ウィンドウ。下辺に2本が横並び](figures/toolbar-dock-27-normal-946.jpg)

![幅711 px。Status Bar の右下から絞っても2本は横並びで全ボタンが見える](figures/toolbar-dock-28-width-711.jpg)

![幅608 px。1段のまま Standard の右側が見切れる](figures/toolbar-dock-29-width-608.jpg)

![幅502 px。1段のまま Standard は左寄りのアイコンのみ表示](figures/toolbar-dock-30-width-502.jpg)

![幅377 px。Standard が下の段へ移り、Transport の右端も見切れる](figures/toolbar-dock-31-width-377.jpg)

![Alt+Space で開く Windows のシステムメニューにサイズ変更がある](figures/toolbar-dock-32-system-size.jpg)

![幅421 pxまで広げても下辺は2段のまま](figures/toolbar-dock-33-width-421-after-wrap.jpg)

![再最大化しても下辺の2段が保持される](figures/toolbar-dock-34-maximized-after-wrap.jpg)

![Standard をドラッグし、下辺を1段に戻した状態](figures/toolbar-dock-35-row-joined-again.jpg)

![1段のまま幅421 pxへ戻した直後。Standard は端がわずかに見える](figures/toolbar-dock-36-width-421-from-single-row.jpg)

![幅407 pxへ絞ると Standard が下段へ移る](figures/toolbar-dock-37-width-407.jpg)

## 通常終了後の復元

本体を通常サイズ 533 × 536 pxに広げ、下辺の Standard を残した状態で Transport だけを浮動化した。設定を保存させるため Segment 子ウィンドウ、Project、本体の順に閉じた。Project を閉じたときに `The Segment 'DockSegment.sgp' has been modified. Save changes?` が表示されたので `No All` を選んだ。調査ではノートやトラック項目の編集をしておらず、保存確認が出た条件の切り分けは未実施。開始時・終了時・再読込後のスナップショットを照合し、Segment ファイルの SHA-256 は一致した。

本体が閉じたことを確認し、同じ実行ファイルとローカル INI で起動した。再起動直後は空の Project Tree。幅533 pxの本体、下辺固定の Standard、浮動 Transport が復元された。File の最近使った Project から開き、Tree の `Target` をダブルクリックしても配置は保たれた。浮動 Transport には対象名と再生・録音の色つきアイコンが戻った。

| 観測時点 | 本体の左上／寸法 | 浮動 Transport の左上／寸法 |
| --- | --- | --- |
| 終了前の検証配置 | (85, 78)／533 × 536 px | (146, 292)／405 × 60 px |
| 同じ INI で別起動した直後 | (85, 78)／533 × 536 px | (146, 292)／405 × 60 px |
| 同じ Project と Segment を開き直した後 | (85, 78)／533 × 536 px | (146, 292)／405 × 60 px |

終了時の INI のバー設定でも、Standard の ID `59392` は下辺のグループ、Transport の ID `59456` は `Floating=1` の横向きグループに保存された。表の画面座標は撮影画像から採った。 [終了時のローカル INI](../../../work/original-gui/UI01-toolbar-docking/20261115T035752164Z/after-custom-exit.ini)

![終了前の幅533 px。本体の下辺に Standard、Timeline 上に浮動 Transport](figures/toolbar-dock-38-custom-before-exit.jpg)

![下辺固定と浮動が混在しても View のチェックは通常の4項目](figures/toolbar-dock-39-custom-view.jpg)

![Project を閉じるときの Segment 保存確認。No All を選んだ](figures/toolbar-dock-40-close-save-prompt.jpg)

![別起動直後の空の Tree。通常ウィンドウと2本の配置が復元された](figures/toolbar-dock-41-custom-restarted.jpg)

![Target を開き直した後も下辺の Standard と Transport の浮動位置を保持](figures/toolbar-dock-42-custom-segment-reopened.jpg)

検証後は再度通常終了し、開始前のローカル INI を復元した。復元前後の INI の SHA-256 は一致した。再起動後の本体は最大化、Project は閉じた状態、上辺に Standard、Transport の順で2段。View の4項目を確認し、Producer は1プロセスの起動状態で検証を終えた。

![調査前の上辺2段に戻し、View の4項目を確認した画面](figures/toolbar-dock-43-normal-restored.jpg)
