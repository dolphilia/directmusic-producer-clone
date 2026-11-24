# UIF-06-07 accordionのBoundaryタブ

## 原版と入力

O。DirectMusic Producer 5.3.0.900の図08を目視した。782×400 pxの `Motif: Heartland - accordion Properties` で、名前欄の下にPerformance BoundaryとAlign Optionsが左右に並ぶ。Start at next markerはオフでフォーカス枠付き、Use Segment's Defaultはオフ、ドロップダウンはBeat。Alignの4つのラジオボタンは灰色。下端にCut Offの最初の2項目と、選択済みのQuick Responseが見える。[原版の図08](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-08-boundary-tab.jpg) · [撮影記録](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md#accordion-のプロパティと選択)

D・I。原版HelpはMotifのBoundaryをSegmentのBoundaryに準じるものとして説明している。図08の下端に隠れた `Cut Off (Regenerate 2ndary Segs)` と `After Prepare Time`、マーカーを選んだときの `If no markers, start:` は原版Helpで確認した。図08ではCut Offの最初の2項目が未選択で、入力STPの `mtfs.resolution` は `0x00001000`。Cut Off用のビットが両方とも0なので、Macの初期表示は3項目目を選択する。原版Motifのドロップダウン全項目と、Alignを選んだときのマーカー欄の動作は未観測。原版SegmentでAlignを選ぶとマーカー欄が無効になる記録がある。MacのMotifは、既存の設定で使えるAlignとマーカーの組み合わせを保持する。[原版HelpのMotif](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/motifproperties.htm) · [原版Helpの境界設定](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/SEPerfBoundaryTab.gif) · [原版Helpの選択肢](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/SEPerfBoundaryList.gif) · [原版Segmentでの観測](../../legacy/windows/docs/analysis/original-gui/seg-10-info-keyboard.md)

L。修正前は取得台帳と一致するQuickStartで採取した。修正後はUIF-06-06でStart Timeと有限ループを保存した2つの作業コピーを使った。[QuickStartの来歴](ui-fidelity-uif-06-02-2026-11-15.md#原版と入力) · [直前の保存結果](ui-fidelity-uif-06-06-2026-11-15.md#端点編集と保存)

## macOS Release版の表示と操作

L・I。修正前は汎用のチェックとドロップダウンが大きく、初期画面から右列の下部とCut Off、Timingに届かなかった。共通の角形チェック、コンパクトなドロップダウン、既存のラジオグループで組み直した。1280／900 ptとも浮動窓は782×400 pxで、枠の上端は原版と同じy=162 px付近、ドロップダウンの上端はy=290 px付近。Macの標準タイトルバー・字形・右端のスクロールバーに差が残る。下段が画面下に隠れたときは、Tabでフォーカスを移すと項目が見える位置へスクロールする。[修正前](../../local/evidence/ui-fidelity/UIF-06-07/baseline-boundary.jpg) · [1280 ptの初期表示](../../local/evidence/ui-fidelity/UIF-06-07/wide-initial.jpg) · [900 ptの初期表示](../../local/evidence/ui-fidelity/UIF-06-07/narrow-initial.jpg) · [画面実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

L。Boundaryタブを開くとStart at next markerにフォーカスし、TabでUse Segment's Default、ドロップダウンへ進んだ。1280 ptではSpaceでドロップダウンを開き、EscでBeatのまま閉じることを確認。矢印とReturnでAlign to Beatを選び、Align Optionsでon any Gridを選択した。900 ptではBeatのままTabを押すと無効なAlignを飛ばしてCut Offに進んだ。Align to Barlineに変えてからon any Beatを選択した。Use Segment's Defaultをオンにすると、保存する境界とAlign選択を表示したまま両方を無効にする。TimingとDefaultのUndo／Redo、Cut Off各項目への移動も照合した。[操作記録](../../local/evidence/ui-fidelity/UIF-06-07/accessibility.json) · [Alignを有効にした画面](../../local/evidence/ui-fidelity/UIF-06-07/wide-grid.jpg) · [下段に移動した画面](../../local/evidence/ui-fidelity/UIF-06-07/wide-cut-focus.jpg)

## 保存と別起動

L。各作業コピーを保存し、別プロセスで既存のMotif・LoopとBoundaryを確認した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-07/wide-reopened-lower.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-07/narrow-reopened-lower.jpg)

| 幅 | マーカー／Default | BoundaryとAlign Options | Cut Off／Timing | `mtfs.resolution` |
| --- | --- | --- | --- | --- |
| 1280 pt | オフ／オフ | Align to Beat、on any Grid | Don't Cut Off／After Prepare Time | `0x00059400` |
| 900 pt | オン／オン | 保存済みのAlign to Barline、on any Beatを無効表示 | Don't Cut Off Secondary Segs／Quick Response | `0x11036000` |

L。STPでは `accordion` の `mtfs.resolution` の4バイトのフィールドだけが変わり、Start Time、有限ループの両端点と回数、Motifの長さ1とReset Variation Order on Playのオフを保持した。PROは `Heartlnd.stp` の `filh` の時刻だけが更新された。参照名、GUID、サイズと残りの3ファイルは変更前と全バイト一致。Release CTestは145件成功した。[独立検証の結果](../../local/evidence/ui-fidelity/UIF-06-07/verification.json) · [検証手順](../../local/evidence/ui-fidelity/UIF-06-07/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-07/ctest-release.log)

UIF-06-07を修正して受入。UI04の掲載9枚をすべて目視した。原版Motifでの動的操作と、各境界設定の今回の再生比較は未検証。次はUIF-06-08でSegment1へのPattern Track追加を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の作業](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
