# UIF-06-06 accordionのLoopタブ

## 原版と入力

O。DirectMusic Producer 5.3.0.900の図07を目視した。782×400 pxの `Motif: Heartland - accordion Properties` でLoopタブが開き、Repeats欄の0が選択されている。Infiniteはオフ。Loop PointsのStartは `1:1:1:0`、Endは `2:1:1:0`。端点の8欄と上下スピン、Reset Loop to Entire Motifは灰色で表示される。[原版の図07](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-07-loop-tab.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md#accordion-のプロパティと選択)

D・L。原版HelpはMotifのLoopタブをSegmentのLoopタブに準じるものとしており、繰り返し回数、Infinite、全体に戻すResetを説明する。修正前の表示は取得台帳と一致するQuickStartで採取した。修正後はUIF-06-05で保存した同素材の作業コピーを各幅で開き、既存のStart TimeとReset Variation Order on Playの保持も照合した。[原版HelpのMotif](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/motifproperties.htm) · [原版HelpのLoop](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/looptab.htm) · [開始位置を保存した記録](ui-fidelity-uif-06-05-2026-11-15.md#編集保存と別起動)

## macOS Release版の差と修正

L・I。修正前は大きいスピンと丸形のInfinite、縦スクロールがあり、初期画面の下にResetが隠れていた。既存のコンパクトな入力枠とスピン、角形チェック、押しボタンを使い、両幅で782×400 pxの初期画面に全項目を収めた。Loop Points枠の上端y=198 px、端点欄の上端y=252／292 pxが原版と一致した。Macの標準タイトルバー、字形、タブと無効スピンの濃淡に差が残る。[修正前](../../local/evidence/ui-fidelity/UIF-06-06/baseline-loop.jpg) · [1280 ptの初期表示](../../local/evidence/ui-fidelity/UIF-06-06/wide-initial.jpg) · [900 ptの初期表示](../../local/evidence/ui-fidelity/UIF-06-06/narrow-initial.jpg) · [画面実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

L・I。LoopタブのクリックでRepeatsを選択する。両幅でTabはInfiniteへ進み、端点とResetが無効なときは飛ばしてLoop見出しへ戻った。有限回数を設定すると端点とResetを編集でき、InfiniteにするとRepeats欄を無効にする。Infiniteを外すと同じ編集画面で直前の有限値に戻った。Repeats 0で下向きスピンを押した際のエラーを修正し、スピンでは範囲の端の値を保つ。900 ptで有限回数の範囲外の直接入力 `4294967295` が拒否され、0に復元することを確認した。原版のキー順、有限回数の上限とスピンの端での挙動は未観測。[操作記録](../../local/evidence/ui-fidelity/UIF-06-06/accessibility.json) · [Infiniteの画面](../../local/evidence/ui-fidelity/UIF-06-06/wide-infinite.jpg)

## 端点編集と保存

L。クリックと上下矢印で回数・端点を調整し、複数欄の未確定入力はEscで復元した。ResetでStartが `1:1:1:0`、Endが `2:1:1:0` に戻り、Undoで編集した端点を復元した。1280 ptではRedoも確認した。900 ptでは端点を編集した状態でInfiniteをオン・オフし、端点と有限回数を保持した。次の有限ループを保存し、各作業コピーを別プロセスで開き直して同じ値を確認した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-06/wide-reopened.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-06-06/narrow-reopened.jpg)

| 幅 | Repeats | Loop Points Start／End | 保持されたMotif Start Time |
| --- | ---: | --- | --- |
| 1280 pt | 2 | `1:2:2:5`／`1:4:3:11`（965／2699 tick） | `1:2:2:17` |
| 900 pt | 3 | `1:1:2:7`／`1:3:4:19`（199／2131 tick） | `1:1:3:23` |

L。STPの変更は `accordion` の `mtfs` の回数と両端点だけ。両方でReset Variation Order on Playはオフのままで、Start Time、Motifの長さ、その他のバイトも元の作業コピーと一致した。PROは `Heartlnd.stp` の `filh` の時刻だけが更新され、実ファイル時刻、参照名、GUID、ファイルサイズを照合した。残りの3ファイルは配布物と全バイト一致。Release CTestは145件成功。[独立検証の結果](../../local/evidence/ui-fidelity/UIF-06-06/verification.json) · [検証手順](../../local/evidence/ui-fidelity/UIF-06-06/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-06/ctest-release.log)

UIF-06-06を修正して受入。UI04は累計8/9枚。原版での動的操作と、今回保存した有限ループの再生音は未検証。次はUIF-06-07で図08のBoundaryタブを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の作業](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
