# UI01　本体メニューの有効状態とキーボード操作

[調査計画](README.md) · [Tree の操作](ui-01-tree-rename.md) · [View の表示切替](ui-01-view-toolbars.md) · [実行記録](../../../work/original-gui/UI01-main-menus/20261115T041701064Z/run.json) · [全状態のメニュー項目とフォーカス](../../../work/original-gui/UI01-main-menus/20261115T041701064Z/menu-matrix.json) · [画像対応表](../../../work/original-gui/UI01-main-menus/20261115T041701064Z/published-figures.json)

## 入力と比較の手順

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）で観測。調査用の原版コピー DirectMusic Producer 5.3.0.900 を、開始時に起動していた1プロセスで使った。本体は最大化し、撮影範囲は 1280 × 752 px。Project Tree、Standard Toolbar、Transport Controls、Status Bar の4項目を表示した。画像の青い光と黒い矢印は操作ツールの表示。

ツールバー検証で使用した `ToolbarDock.pro` と `DockSegment.sgp` から専用の作業コピーを作った。Segment の論理名は `Target`。4小節の 4/4 で Sequence、Band、Marker などを表示できる。以下の状態で本体メニューの見出しをクリックし、項目の順序と有効状態、Esc で閉じた後のフォーカスを記録した。キーボードから開く試行は別に行った。

| 状態 | 再現する操作と目印 |
| --- | --- |
| Project 未読込 | 本体を開き、Tree が空であることを確認 |
| Project 行 | Ctrl+O で試験コピーの Project を開く。Tree の `ToolbarDock` が青い |
| 未読込のファイル行 | Project の ＋ を押し、`DockSegment.sgp` を1回クリック。論理行はまだない |
| Segment 表示中の論理行 | ファイル行をダブルクリックして Segment を表示。ピアノロールに一度フォーカスを移し、Tree の `Target` を1回選択。青い行を選び直して名前入力に入った試行は比較から外した |
| Timeline の空セル | Sequence のノートのないセルをクリック。選択色の赤いノートがない |
| Timeline のノート選択 | 空セルから Ctrl+A。Sequence のノートが青から赤に変わる |
| Segment の子を閉じた論理行 | メニュー右端の子ウィンドウの × を押し、Tree の `Target` をクリック。中央は灰色の作業領域で、論理行は残る |

![開始時の空の Project Tree、上辺2段と本体の5メニュー](figures/main-menu-01-initial.jpg)

![ToolbarDock の Project 行を選んだ直後。右は空の作業領域](figures/main-menu-02-root.jpg)

![未読込のファイル行 DockSegment.sgp。論理行と子ウィンドウはまだ表示されていない](figures/main-menu-03-unloaded-file.jpg)

![Segment が表示され、Tree の論理行 Target が青い選択状態](figures/main-menu-04-logical-open.jpg)

![展開した Sequence 上の空セルをクリック。ノートは青、位置線は赤](figures/main-menu-05-timeline-empty.jpg)

![Ctrl+A 後の Sequence。選択したノートは赤](figures/main-menu-06-timeline-selected.jpg)

![子ウィンドウだけを閉じた後の青い論理行。Window が消え、Transport の対象名は表示される](figures/main-menu-07-logical-closed.jpg)

## File と Import

子ウィンドウがないときの上部は File、Edit、View、Add-Ins、Help の5見出し。最大化した Segment を開くとその子のアイコンと右端の子ウィンドウボタンが現れ、各見出しは右にずれる。Window が Add-Ins と Help の間に加わる。子だけを閉じると5見出しに戻り、読み込み済みの論理行と Transport の対象名は残った。

- Project 未読込時は `New…`（Ctrl+N）、`Open Project…`（Ctrl+O）、`Import File into Project…`、最近使った Project 4件、`Exit` が通常色。 `Insert Files into Project…`（Ctrl+I）、`Save Project`、`Duplicate Project…`、`Close Project`、`Runtime Save All Files` は灰色。
- Project 読込後はこれら5項目が有効になる。Save Project、Duplicate Project、Close Project、Runtime Save All Files の表示には `ToolbarDock` が入る。今回、単独のファイル行や論理行、Timeline の選択を変更しても Project コマンドは有効だった。
- Segment が表示されると、`Save DockSegment.sgp`（Ctrl+S）、`Save DockSegment.sgp As…`、`Runtime Save As…` が追加されて有効になる。追加された `Print…`（Ctrl+P）、`Print Preview`、`Print Setup…` は灰色。子を閉じるとこの6項目は消える。

![Project 未読込の File。Insert、Save Project、Duplicate、Close、Runtime Save All が灰色](figures/main-menu-08-file-idle.jpg)

![Project を開いた後の File。関係する項目が有効になり、ToolbarDock の名前が入る](figures/main-menu-09-file-root.jpg)

![Segment が開いているときの File。文書用の Save、Save As、Runtime Save As と灰色の印刷3項目が加わる](figures/main-menu-10-file-editor.jpg)

`Import File into Project…` は Project 未読込でも右向き矢印があり、サブメニューを開ける。配下は `MIDI File(s) as Segment(s)…`、`Wave File(s) as Segment(s)…`、`Wave File(s) as Segment Variation(s)…`、`IMA Section File as Segment…` の4項目。Project 未読込では全部が灰色で、読込後は全部が黒で表示された。

![Project 未読込でも Import のサブメニューを開ける。4項目はすべて灰色](figures/main-menu-11-import-idle.jpg)

![Project の読込後は同じ4項目が有効](figures/main-menu-12-import-project.jpg)

## Edit の文脈と有効状態

表は見出しをマウスでクリックして開いた結果。子ウィンドウの有無で項目そのものが切り替わり、項目が同じ場合も選択対象で有効状態が変わる。

| 状態 | 項目数 | 有効だったコマンド |
| --- | ---: | --- |
| Project 未読込 | 6 | なし |
| Project 行 | 6 | Delete |
| 未読込のファイル行 | 6 | Copy、Delete |
| Segment 表示中の論理行から開く | 10 | Select All、Insert、Add Track(s)…、Delete Track(s) |
| Timeline の空セル | 10 | Select All、Insert、Add Track(s)…、Delete Track(s) |
| Timeline のノート選択 | 10 | Cut、Copy、Select All、Insert、Delete、Add Track(s)…、Delete Track(s) |
| Segment の子を閉じた論理行 | 6 | Cut、Copy、Delete |

本体用の Edit は `Undo`（Ctrl+Z）、`Redo`（Ctrl+Y）、`Cut`（Ctrl+X）、`Copy`（Ctrl+C）、`Paste`（Ctrl+V）、`Delete`（Del）の順。Segment 用では Paste 自体が右矢印付きになり、その下に `Select All`（Ctrl+A）、区切り、`Insert`（Ins）、`Delete`（Del）、区切り、`Add Track(s)…`（Ctrl+Ins）、`Delete Track(s)`（Ctrl+Del）と続く。Undo、Redo、Paste はこの比較の間は灰色。履歴や Producer 内でコピーしたノートがある場合の挙動は別事例で観測済み。 [貼付けと履歴](seg-05-clipboard-history.md)

![Project 未読込の Edit。6項目すべて灰色](figures/main-menu-13-edit-idle.jpg)

![Project 行の Edit。Delete のみ有効](figures/main-menu-14-edit-root.jpg)

![未読込のファイル行の Edit。Copy と Delete が有効](figures/main-menu-15-edit-file.jpg)

![Segment が表示中の論理行から開いた Edit。Segment 用の10項目](figures/main-menu-16-edit-logical-active.jpg)

![空セルからクリックで開いた Edit。Select All、Insert、Add Track(s)、Delete Track(s) が有効](figures/main-menu-17-edit-empty.jpg)

![ノート選択後にメニューをクリック。Cut、Copy、Delete が有効](figures/main-menu-18-edit-selected.jpg)

![子を閉じた論理行の Edit。Cut、Copy、Delete が有効な本体用の6項目](figures/main-menu-19-edit-logical-closed.jpg)

### Alt+E とクリックで有効表示が更新される順序

1. Sequence の空セルで Edit をクリックし、Cut・Copy・Delete が灰色であることを確認する。閉じてピアノロールに戻り、Ctrl+A。ノートが赤になる。
2. **Alt+E** で開くと、赤いノートが見えるまま3項目は灰色だった。時間を置いて撮影しても灰色が続いた。Esc でドロップダウンとメニューバーを抜ける。
3. 同じ選択で Edit の見出しを **クリック** すると3項目が黒になる。閉じて同じ選択から Alt+E で開いた結果も黒だった。
4. Esc で抜けて Sequence の空セルをクリック。ノートが青に戻る。もう一度 **Alt+E** で開くと3項目は黒のままだった。同じ空セル状態で Edit を **クリック** から開き直すと灰色になった。

この順序では、Alt+E で開いたメニューに、選択を変える前の有効表示が両方向で残った。検証範囲は表示と UI Automation の有効状態。表示が古い場合の Cut・Delete の実行結果は未確認。

![赤いノートを選択して Alt+E。Cut、Copy、Delete が灰色のまま](figures/main-menu-20-edit-key-stale-disabled.jpg)

![同じ赤いノートの選択からクリックで開き直すと3項目が有効](figures/main-menu-21-edit-mouse-refreshed-enabled.jpg)

![クリックで更新した後の Alt+E は3項目が有効](figures/main-menu-22-edit-key-retains-enabled.jpg)

![空セルをクリックしてノートが青くなっても Alt+E で開くと黒い3項目を保持](figures/main-menu-23-edit-key-stale-enabled.jpg)

![同じ空セル状態でクリックから開くと3項目が灰色に戻る](figures/main-menu-24-edit-mouse-refreshed-disabled.jpg)

## View、Add-Ins、Window、Help

| メニュー | 内容と状態の差 |
| --- | --- |
| View | 7状態すべてで12項目が有効。上から Project Tree（Shift+F11）、Standard Toolbar、Bookmarks、Status Bar、Transport Controls、Transport Options、Output Status、Secondary Segment Toolbar、Synth Status、Wave/MIDI Export Toolbar、DLS Conditions (Audition)、区切り、Properties（F11）。チェックは今回の4項目 |
| Add-Ins | `Message Window` の1項目が有効 |
| Window | Segment が表示される3状態でのみ見出しが現れた。Cascade、Tile Horizontally、Tile Vertically、Arrange Icons、区切り、Close All、区切り、チェック付きの `1 Segment: Target`。各項目は通常色 |
| Help | `Contents` と About の2項目が有効。子がないと `About DirectMusic Producer…`、Segment が表示中は `About Segment Designer…` |

![Segment が開いていても View のチェックは調査用4項目](figures/main-menu-25-view-editor.jpg)

![Add-Ins にある1項目 Message Window](figures/main-menu-26-add-ins.jpg)

![本体の Help。Contents と About DirectMusic Producer](figures/main-menu-27-help-main.jpg)

![Segment の Help。Contents と About Segment Designer](figures/main-menu-28-help-segment.jpg)

![Alt+W で Window。配置コマンドとチェック付きの Segment: Target](figures/main-menu-29-window-active.jpg)

## キーボードでメニューをたどる

| 操作 | 観測結果 |
| --- | --- |
| 左 Alt 単独 → 下矢印 / F10 → 下矢印 | 単独キーの直後にはドロップダウンがなく、続く下矢印で File が開いた。操作ツールの汎用 `Alt` 名を使った開始直後の試行では開かず、左 Alt を明示した追試と F10 で確認した |
| Alt+F / Alt+E / Alt+V / Alt+A / Alt+W / Alt+H | File、Edit、View、Add-Ins、Window、Help を直接開いた。Alt+W は Segment 表示中に確認 |
| 左右矢印 | ドロップダウンを開いたまま見出しを切り替える。Project 未読込で File → Edit → View → Add-Ins → Help → 本体の Windows システムメニュー → File の順を右矢印で確認。左矢印では File → システムメニュー → Help と戻った |
| File で下矢印2回 | Project 未読込時でも New → Open Project → 灰色の Insert Files into Project と枠が移る。灰色の行でも Status Bar に `Insert one or more files into an existing Project` と出た |
| 灰色の Insert Files 行で Enter | File は閉じ、ファイル選択ダイアログは開かなかった |
| Import に移動して右矢印 | 右側にサブメニューが開き、親行に輪郭、子の先頭に淡い選択背景が出る |
| サブメニューから Esc を順に押す | 1回目はサブメニューだけ閉じる。2回目で File が閉じ、見出しの下線が残る。3回目で下線が消え、作業領域へ戻る |
| 論理行を選択 → Alt+W → Esc 2回 → 上矢印 | `Target` から1つ上の `DockSegment.sgp` に青い選択が移り、Tree にキーが届くことを確認 |

File をキーボードで開いてから最初の Esc だけで閉じた段階では Ctrl+O を送っても Open Project は表示されなかった。さらに Esc を押した後は Ctrl+O でダイアログが開いた。Timeline では、選択した赤いノートは Alt+E を Esc で閉じても赤のままだった。UI Automation のフォーカス名はメニュー遷移直後に直前の項目を返す場合があったため、枠と下線の画面上の状態および次のキー操作で照合した。

![左 Alt を単独で押した直後。ドロップダウンはまだ表示されない](figures/main-menu-30-alt-alone.jpg)

![左 Alt の後の下矢印で File が開く](figures/main-menu-31-alt-down.jpg)

![灰色の Insert Files 行に枠が移動し、Status Bar に項目の説明が出る](figures/main-menu-32-disabled-focus.jpg)

![灰色の Insert Files で Enter。メニューは閉じてダイアログは開かない](figures/main-menu-33-disabled-enter.jpg)

![Help の右隣には Windows のシステムメニューが開く](figures/main-menu-34-system-cycle.jpg)

![最初の Esc で Import サブメニューだけが閉じる](figures/main-menu-35-escape-submenu.jpg)

![次の Esc で File のドロップダウンが閉じ、アクセスキーの下線が見える](figures/main-menu-36-escape-dropdown.jpg)

![F10 に続く下矢印でも File が開く](figures/main-menu-37-f10-down.jpg)

![Window を Esc で閉じたあと上矢印で Target から DockSegment.sgp へ移動](figures/main-menu-38-focus-back-tree.jpg)

## 検証終了時

子ウィンドウを閉じて `File → Close Project ToolbarDock` を選ぶと、Segment の保存確認が開いた。`No All` を選び、Segment ファイルは固定入力と同じ 1,348 bytes、同じ SHA-256 であることを確認した。セッション側の Project ファイルは 372 bytes から 1,580 bytes に書き換わった。固定入力側の Project と Segment は開始時と一致する。 [ファイルとプロセスの照合](../../../work/original-gui/UI01-main-menus/20261115T041701064Z/audit.json)

Project を閉じた後は Tree と Transport の対象欄が空になった。Transport の再生ボタンには緑色が残り、起動直後の灰色表示とは異なった。今回はその表示を記録した時点で、Producer 1プロセス、上辺2段と View の4項目表示の状態で終了した。

![Project を閉じたときに出た Segment の保存確認](figures/main-menu-39-save-prompt.jpg)

![Project を閉じた後の View。必要な4項目にチェック](figures/main-menu-40-final-view.jpg)
