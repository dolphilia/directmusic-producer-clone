# UIF-06-01 Styleの新規作成と初期表示

## 原版の観測

O。UI04の図01と図02を個別に目視した。DirectMusic Producer 5.3.0.900の2026-10-03撮影で、図01は474×660 px、図02は2852×1460 px。`Create New File(s)` はProjectを初期選択し、Styleを含む全11候補を表示する。`Use Default Names` はオンでNameは灰色。図02は子窓最大化と複数段のツールバーで、専用の `NativeStyle > Style1.stp > Style1` の下にBands、Motifs、Patternsが並ぶ。上部は4/4と音符、Tempo 120.00とスピン、BandsのBand1とDefaultのチェック。上段の表は7列で、Pattern1は長さ1、4/4、Groove RangeとDest Rangeがともに1〜100、Embellishmentは空、Chord Rhythmは第1拍の線と残り3拍の印。下段のMotif一覧は空で、中央付近に水平の境界がある。[図01 新規作成](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-01-new-files.jpg) · [図02 初期画面](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-02-new-style.jpg) · [操作と撮影の来歴](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md#style-文書の新規作成)

O。保存記録はCtrl+Sと `Save Project NativeStyle` を実行し、1,792 bytesのSTPと1,710 bytesのPROを得た。独立解析では `filh` のファイルGUID、更新時刻、サイズと文書GUID、`Style1.sty` の実行用名、表示名Style1、`ndsc` の4/4を確認している。原版の保存物の実体は作業ツリーに収録されていない。[Windows側の保存構造](../../legacy/windows/docs/analysis/jazp-contract.md#2026-10-04-新規styleのnative-project保存) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-01/reference.sha256)

## macOS Release版の修正

L。macOS 15.6.1、Retina 2×の1280×828 ptと900×828 ptで、空の合成Project `NativeStyle` を使った。図02のStyle子窓に合わせてMacでもStyleを最大化し、比較の座標はエディターの上端を基準にした。ツールバーはMacの通常表示で、原版には別Projectと追加のツールバーが表示されている。修正前からダイアログの候補順、初期選択、既定名、BandとPatternの値は一致していた。Styleの枝は閉じたままで、上部に大きなバンド選択、横幅で伸びる表の列、下端に編集ボタンがあった。[修正前の最大化画面](../../local/evidence/ui-fidelity/UIF-06-01/baseline-maximised.jpg) · [作成ダイアログの採取](../../local/evidence/ui-fidelity/UIF-06-01/wide-new.jpg) · [比較Projectの生成](../../local/evidence/ui-fidelity/UIF-06-01/prepare.cpp)

L・I。作成時にStyleの枝を開き、紫のStyleアイコンと3フォルダーを表示する。Style Designerには固定幅の上部操作欄、Tempoのスピン、原版に近いチェックとプルダウン、灰色の見出しと固定位置の7列、額縁付きの2一覧を使った。原版画像ではエディター上端から見出し線と最初の行の上端まで52／96 px。修正前は68／112 px、修正後の両幅は50／92 pxで、Retina上では25／46 pt。両幅で右端のChord Rhythmも読めた。時間表示の音符はMacの拍子設定ボタン内に描き、スピンはMacで1 BPM刻みとした。従来の編集ボタンは一覧とBandsのコンテキストメニューへ移した。原版の音符部・スピン・コンテキストメニューの実操作は図01・02から判定できない。[1280 ptの初期画面](../../local/evidence/ui-fidelity/UIF-06-01/wide-maximised.jpg) · [900 ptの初期画面](../../local/evidence/ui-fidelity/UIF-06-01/narrow-maximised.jpg) · [Style Designer](../../apps/desktop/src/editors/StyleEditor.cpp) · [Project TreeとFileメニュー](../../apps/desktop/src/Main.cpp)

## 操作と保存の照合

L。1280 ptはFileからStyleをクリックしOK、900 ptはProjectから下矢印8回でStyleを選びReturnで作成した。900 ptで先にEscを試し、文書が増えずPROのハッシュが一致することを確認した。作成直後は両幅でStyle1の3フォルダー、4/4、120.00、Band1のDefault、Pattern1と空のMotif一覧を確認。1280 ptでTempoを121.00から120.00へ戻す操作、BandsメニューからBand1を開く操作、空欄からMotifを追加してUndoする操作を確認した。900 ptではPattern1行でShift+F10から編集メニューを開いた。[画面と操作記録](../../local/evidence/ui-fidelity/UIF-06-01/accessibility.json)

L。Command+Sで `Style1.stp` とProjectのフォルダーを初期値にしたmacOSの保存シートが開く。確定後はSTPだけが書き込まれ、PROのハッシュは入力と一致。`File > Save Project NativeStyle` で参照を確定した。別プロセスで両幅のPROを開くと、Style1のエディターに4/4、120.00、既定のBand1、Pattern1の長さと両範囲が復元された。900 ptでStyle1を展開し、3フォルダーが見えることも確認した。別起動の前後でSTP・PROのSHA-256は一致した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-01/wide-reopened.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-01/narrow-reopened.jpg)

L。独立RIFF検査で、両幅のSTPは1,584 bytes、4/4、120.00、Band1、Pattern1と参照Part、Groove／Destの1〜100、`rhtm` の第1拍、Motif 0件。新しく採番するGUIDを対応付けると修正前のSTPと一致した。PROは300 bytesで `filh` 44 bytesのサイズと文書GUID、保存名 `Style1.stp`、実行用名 `Style1.sty`、表示名 `Style1` を照合した。Macの参照には原版資料にある `ndsc` がない。Release CTestは145件成功した。[独立検証](../../local/evidence/ui-fidelity/UIF-06-01/verification.json) · [検証スクリプト](../../local/evidence/ui-fidelity/UIF-06-01/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-01/ctest-release.log)

UIF-06-01を修正して受入。原版のSTP・PROとのバイト比較、`ndsc` を含む保存メタデータの差、スピンの刻みと音符部の実操作は保留する。UI04は累計2/9枚を目視した。次はUIF-06-02でHeartlandの一覧とツリーを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の作業](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
