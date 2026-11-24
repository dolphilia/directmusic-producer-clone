# UIF-06-05 accordionのMotifタブ

## 原版と入力

O。DirectMusic Producer 5.3.0.900の図06を目視した。782×400 pxの `Motif: Heartland - accordion Properties` にMotif・Loop・Boundaryの3タブ。Motif Nameは `accordion`。Lengthは値1を載せた押しボタンで、右に `Measure(s)` がある。Reset Variation Order on Playはオン。Start Timeの下にBar・Beat・Grid・Tickの各欄と上下のスピンがあり、初期値は `1:1:1:0`。[原版の図06](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-06-motif-tab.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md#accordion-のプロパティと選択)

D。原版HelpはLengthをクリックして1〜999小節に設定すること、ResetがオンならMotifを演奏するたびにVariationの周期を先頭から始めること、Start TimeがMotif内の開始点であることを説明している。配布物のQuickStart 5ファイルを取得台帳と再照合し、幅ごとに別の作業コピーを開いた。[原版Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/motifproperties.htm) · [QuickStartの来歴](ui-fidelity-uif-06-02-2026-11-15.md#原版と入力)

## macOS Release版の差と修正

L・I。修正前のPropertiesは820×820 pxで、傾斜したタブ、直接入力するLength、大きいスピンと余白があった。Motif Propertiesの初期寸法を391×172 ptの内容領域にし、Motif用のウィンドウ寸法を記憶する。既存の直線的なタブ、押しボタン、チェック枠、コンパクトなスピンを使い、Lengthの単位とStart Timeの配置を揃えた。LengthをクリックまたはSpaceで開き、1〜999小節を確定・取消しできる。Macの初期画面は両幅とも782×400 px。画像でMotif Name欄の枠の上端y=150 px、Start Timeの4欄の上端y=354 pxが原版と一致した。タイトルバーはmacOSの標準描画を使い、字形、枠やスピンの濃淡は差が残る。[修正前](../../local/evidence/ui-fidelity/UIF-06-05/baseline-wide.jpg) · [修正後の1280 pt](../../local/evidence/ui-fidelity/UIF-06-05/wide-initial.jpg) · [修正後の900 pt](../../local/evidence/ui-fidelity/UIF-06-05/narrow-initial.jpg) · [画面実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

L。1280 ptでNameからTabを押すとLength、Resetの順。両幅でResetからBar→Beat→Grid→Tickへ移ることを選択色で確認した。タブ見出しを選択して左右矢印でLoop、Boundaryへ進み、Motifに戻れた。1280 ptではLengthのSpaceによる表示、2小節への確定とUndo、Escでの取消しを確認し、900 ptでもLengthのクリックとEsc後のフォーカス復帰を確認した。[操作記録](../../local/evidence/ui-fidelity/UIF-06-05/accessibility.json) · [1280 ptでGridへ移動](../../local/evidence/ui-fidelity/UIF-06-05/wide-focus-grid.jpg)

## 編集、保存と別起動

L。1280 ptでは3欄の未確定値をEscでまとめて復元した。スピンのクリックでBeatを2、上矢印でGridを2に進め、Tick 17をReturnで確定した。UndoでTick 0、Redoで17。Start Timeだけを先に保存し、次にResetをオフにして、開始位置を保ったままUndo／Redoと保存を確認した。900 ptでは逆順で、先にResetだけを保存した。Tickの入力をEscで取り消し、Gridのクリックと上矢印、TickのReturnで `1:1:3:23` にした。Undo／Redoと保存を確認した。各作業コピーを別プロセスで開き、1280 ptで `1:2:2:17`、900 ptで `1:1:3:23`、両方でResetオフとLength 1を確認した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-05/wide-reopened.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-05/narrow-reopened.jpg)

L。各中間保存と最終保存を独立に解析した。STPは `accordion` の `mtfs` の開始位置（977または407 tick）と `ptnh` のVariation保持フラグだけが、操作に応じて変わった。PROは `Heartlnd.stp` の `filh` の時刻だけが更新され、実ファイル時刻、参照名、GUIDと108,480バイトのサイズを照合した。他の配布ファイル3点は全バイト一致。Release CTestは145件成功。[独立検証の結果](../../local/evidence/ui-fidelity/UIF-06-05/verification.json) · [検証手順](../../local/evidence/ui-fidelity/UIF-06-05/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-05/ctest-release.log)

UIF-06-05を修正して受入。UI04は累計7/9枚。原版のLength設定画面の詳細、スピンの端での動作とキー順は未観測。変更後のVariation周期の音声比較は今回未検証。次はUIF-06-06で図07のLoopタブを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の作業](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
