# UI01・SEG-13 Project Tree の選択と名前変更

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）で DirectMusic Producer 5.3.0.900 の作業コピーを使用。実行ファイルの SHA-256 は `c330bb2ca2c885f4157ec9dce060f64957e33e88192b6547630c2db5f1a65a22`。本体は最大化した1280 × 752 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。画像の黒矢印と青い強調表示は操作ツールの表示。再生は停止した状態で操作した。 [撮影原本40枚と操作記録](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/published-figures.json) · [実行ファイルと固定入力](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/run.json) · [Windows と DPI](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/display-environment.json)

## 入力

専用 Project **TreeRename** に次の3ファイルを置いた。Project Tree では物理ファイル行の子に論理名が表示される。編集は作業コピーで行い、元の入力と操作後のファイルを採取して照合した。 [準備手順](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/prepare_tree_study.py)

| 物理ファイル名 | 開始時の論理名 | 用途 |
| --- | --- | --- |
| A-Caller.sgp | Caller | 第2小節先頭の Primary Segment Trigger が B を参照 |
| B-Target.sgp | Target | 改名対象。ファイル名は D-Lead.sgp に変更する |
| C-Other.sgp | Other | ファイル名・論理名の競合用。同じ音符の内容で B と別の GUID |

## 1. Tree のキーボード移動

開いた直後、Project ルートだけが表示され、名前が青い選択背景と点線枠で囲まれた。作業領域は灰色。Tree にフォーカスを置いた状態で試した。

| 操作 | この Tree での結果 |
| --- | --- |
| 折り畳まれたルートで → | ルートを展開し、選択はルートに残る |
| 展開したルートでもう一度 → | 最初のファイル行 A を選ぶ |
| ↓、続いて Shift+↓ | A → B → C と選択が移る。Shift を押した試行でも C だけが青い |
| C で Ctrl+↑ | C の選択表示を維持 |
| C で ←、続いてルートで ← | 1回目でルートへ移り、2回目で折り畳む |
| 未読込の A のファイル行で Enter | A が読み込まれ、親タイトルに Segment: Caller、Tree の選択は子の Caller |
| 展開した D が最後にある状態で End | 最後に見えている子の LeadTag を選ぶ。続けて Enter でエディターが開く |

![Project を開いた直後。選択された折り畳みルート](figures/tree-rename-01-tree-root-collapsed.jpg)
![1回目の右矢印。ルートの選択を保って子ファイル3本を表示](figures/tree-rename-02-keyboard-expand.jpg)
![もう一度右矢印を押すと先頭ファイル A を選ぶ](figures/tree-rename-03-keyboard-first-child.jpg)
![Shift+下矢印。C-Other.sgp の選択だけが青い](figures/tree-rename-04-keyboard-shift-down.jpg)
![ルートで左矢印。子ファイルの行が隠れる](figures/tree-rename-05-keyboard-collapse.jpg)
![A のファイル行で Enter。Caller の論理行が選ばれ Timeline が開く](figures/tree-rename-06-keyboard-enter-file.jpg)

## 2. ファイル行の Rename…

Caller を表示したまま、参照で読み込まれている **B-Target.sgp** のファイル行を右クリック。Delete と Properties の間に **Rename…** がある。選択すると Tree の同じ位置に白い一行編集欄が現れ、拡張子を含む **B-Target.sgp** が青く全選択される。F2 も同じ欄を開いた。自動操作の文字列入力で表示が変わらない試行があったため、インライン欄の以降の試行は各文字のキー入力で実施した。

![ファイル行を右クリック。下部に Rename…](figures/tree-rename-07-file-menu.jpg)
![Rename… 直後。拡張子を含む名前が全選択されている](figures/tree-rename-08-file-inline.jpg)

### 取消し、競合、確定

| 入力と操作 | 画面 | ファイル |
| --- | --- | --- |
| `zcancel` を入力して Esc | インライン欄が消え、B-Target.sgp の青い選択へ戻る | 初期ファイルと全バイト一致 |
| `C-Other.sgp` を入力して Enter | 警告を表示。OK で元の B の行に戻る | B と C のファイル内容を維持 |
| `D-Lead` を入力して Enter | 同じ位置の行名が **D-Lead.sgp** に変わる。Caller の Trigger は **Target** のまま | 直後から D-Lead.sgp があり、B-Target.sgp はなくなる。D のバイト列は B と一致 |

競合時の警告は406 × 147 px、タイトル **DirectMusic Producer**。黄色い警告アイコンと、`Error renaming 'B-Target.sgp'. 既に存在するファイルを作成することはできません。` の2行、右下に **OK** がある。正しい改名の確定直後は Tree が A、D、C の順で、C を開いてからは A、C、D の順になった。

改名直後の Caller と `.pro` はまだ元の内容。Trigger の Properties は **TreeRename: Target**、Bar 2、Beat 1、Tick 0。その後 Caller を Ctrl+S すると、保存された `DMRF` の物理ファイル名は **D-Lead.sgp**、論理名は **Target**、Segment の GUID は改名前の値だった。 [取消し後のファイル](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/fs-19-physical-cancel.json) · [競合後のファイル](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/fs-23-physical-conflict.json) · [確定直後のファイル](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/fs-26-physical-renamed.json) · [Caller 保存後の参照](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/audit.json)

![取消し用の zcancel をインライン欄に入力](figures/tree-rename-09-file-cancel-input.jpg)
![Esc 後。B-Target.sgp の選択と Caller の Target ラベルが戻る](figures/tree-rename-10-file-cancel-result.jpg)
![別のファイルで使われている C-Other.sgp を入力](figures/tree-rename-11-file-conflict-input.jpg)
![ファイル名の競合で出る警告。単一の OK ボタン](figures/tree-rename-12-file-conflict-error.jpg)
![拡張子を付けず D-Lead と入力](figures/tree-rename-13-file-no-extension-input.jpg)
![Enter 後。Tree のファイル行は D-Lead.sgp。並びはまだ A、D、C](figures/tree-rename-14-file-rename-result.jpg)
![物理ファイル名を変更した直後も、Trigger Properties の論理名は Target](figures/tree-rename-15-file-reference-retained.jpg)

## 3. ファイル行と論理行で切り替わる対象

Caller を表示した状態で C のエディターも一度開き、Caller に戻した。C のファイル行で F11 を開いた状態から、D の物理ファイル行を左クリックすると **D-Lead.sgp Segment File Properties** に切り替わった。Design にパス、作成・更新時刻、サイズ（ここでは1348バイト）、隣に Runtime タブがある。この時点の親タイトルと Transport は Caller。

D のファイル行で → を1回押すと子の Target が現れ、ファイル行の選択を保持。もう1回 → を押すと Target が選ばれ、**Target Segment Properties** に切り替わる。親タイトルと Timeline は Caller のまま、Transport は **D-Lead.sgp: Target**。Target の Segment ページでは Length と Start at の欄が灰色。その論理行で Enter を押すと Target のエディターが手前になり、親タイトルも **Segment: Target** へ切り替わった。

![D の物理ファイル行。Design と Runtime のファイルプロパティ](figures/tree-rename-16-file-design-properties.jpg)
![右矢印1回。D を展開し、ファイル行が選択されたまま](figures/tree-rename-17-file-expanded-keyboard.jpg)
![右矢印2回目。子の Target、Properties、Transport が切り替わり、編集画面は Caller](figures/tree-rename-18-logical-properties-selection.jpg)
![論理行で Enter。親タイトルとエディターが Target に切り替わる](figures/tree-rename-19-logical-enter-editor.jpg)

## 4. 論理名での取消しと同名の確定

D の論理行を右クリックすると **New**、**Rename…**、**Properties** が並ぶ。Rename… と F2 はどちらも同じ位置に一行の入力欄を開き、**Target** 全体が青く選択された。`TempTag` を入力して Esc で閉じると、子の名前、親タイトル、Transport は Target のまま。採取した3本の SGP は直前と一致した。

同じ欄に、C の論理名と同じ **Other** を入力して Enter で確定した。入力が受け入れられ、D の子、親タイトル、Transport のコロン以降が Other に変わった。Window メニューには **Segment: Other** が2件と **Segment: Caller** が1件。Caller に戻すと Trigger のラベルも **Other**。候補の **TreeRename: Other** は同じ表記の2行で、ファイル名は表示されない。

Enter 直後の D はディスクにまだ論理名 Target を保存していた。D のファイル行から **Save D-Lead.sgp** を実行すると論理名 Other が保存された。さらに Caller を保存した時点で `DMRF` も Other。参照先の物理ファイル名は **D-Lead.sgp**、GUID は D のもの。両ファイルに Other が保存された状態で Project を閉じて開き直しても、Caller を開くと D が読み込まれ、Trigger に Other が出た。C の内容は試験前と全バイト一致。 [Enter 直後のディスク内容](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/fs-47-duplicate-in-memory.json) · [D を先に保存した時点](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/fs-51-duplicate-target-saved.json) · [両方を保存した時点](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/fs-58-duplicates-both-saved.json)

![論理行のメニュー。New、Rename…、Properties](figures/tree-rename-20-logical-menu.jpg)
![論理名の入力欄で TempTag を入力した状態](figures/tree-rename-21-logical-cancel-input.jpg)
![Esc 後。Tree、Transport、タイトルに Target](figures/tree-rename-22-logical-cancel-result.jpg)
![D の論理名欄に既存の論理名 Other を入力](figures/tree-rename-23-logical-conflict-input.jpg)
![Enter 後。別ファイルの配下に Other が2件あり、開いている D のタイトルも Other](figures/tree-rename-24-logical-conflict-accepted.jpg)
![Window メニューに Segment: Other が2件](figures/tree-rename-25-logical-duplicate-windows.jpg)
![Caller の Trigger の候補。TreeRename: Other が2件](figures/tree-rename-26-logical-duplicate-reference-choices.jpg)
![両方の Other を保存して開き直した後、Caller が D を読み込んだ状態](figures/tree-rename-27-logical-duplicate-reopened.jpg)

## 5. 保存する順序と再起動後の名前

D の論理行を F2 で **LeadTag** に変更し、Enter。D のタイトル、Transport、子の行が即時に変わった。Caller に切り替えると、Trigger のラベルと F11 の値にも **LeadTag** が出る。この段階のディスク上は両方とも Other。改名直後の Edit メニューでは、Tree と D のピアノロールの片方ずつにフォーカスした2回で Undo と Redo が灰色だった。

1. Caller だけを Ctrl+S した。Close Project で **D-Lead.sgp** の変更確認が出たので **No All**。保存された Caller の参照名は **LeadTag**、保存された D は **Other**。
2. 通常終了して別プロセスで A を開いた。ファイル指定を挟まず、C と D の両方が Other を持つ状態で D が読み込まれた。画面のラベルと Properties は **Other**。A のディスクは開いただけでは **LeadTag** のまま。Caller を Ctrl+S すると `DMRF` も **Other** を記録した。
3. D の論理名を再度 **LeadTag** にし、今度は D を先に保存した。D の保存後も Caller のディスクは Other を保持し、Ctrl+S して初めて LeadTag になった。閉鎖後に再起動して、Caller の Trigger と D のエディターの両方に LeadTag が戻った。

| 採取点 | Caller の参照名 | D の保存済み論理名 |
| --- | --- | --- |
| 最初の LeadTag の Enter 直後 | Other | Other |
| Caller だけ保存して D の編集を破棄 | LeadTag | Other |
| 別起動で表示を確認した直後 | LeadTag | Other |
| 再読込後に Caller を再保存 | Other | Other |
| 再度改名し、D を先に保存 | Other | LeadTag |
| その後 Caller も保存 | LeadTag | LeadTag |

表はディスク内容。最後の再起動前後で A、C、D の SGP は一致した。Sequence のイベントは各採取点で初期値と一致した。D を論理名変更後に保存した時点では、同じ1920クロックの `play` を持つ `LIST MARK` が初期1個から2個、次の読込後の保存では3個になった。発音への影響は未確認。 [Caller だけを保存した時点](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/fs-76-only-caller-closed.json) · [D を先に保存した時点](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/fs-98-target-first-saved.json) · [全採取点の照合](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/audit.json)

![LeadTag の確定直後。Tree、親タイトル、Transport の末尾が変わる](figures/tree-rename-28-logical-unique-in-memory.jpg)
![まだ D を保存していない時点で Caller の Trigger と Properties も LeadTag](figures/tree-rename-29-logical-unique-caller-display.jpg)
![Caller だけ保存して閉じると D-Lead.sgp の変更確認](figures/tree-rename-30-logical-save-target-warning.jpg)
![別プロセスの Caller。D の保存済みの旧名 Other が表示される](figures/tree-rename-31-logical-name-from-target-after-restart.jpg)
![改名後に D のピアノロールへフォーカスした Edit。Undo と Redo は灰色](figures/tree-rename-32-logical-edit-undo-disabled.jpg)
![両方を保存する直前の Caller。参照先は LeadTag](figures/tree-rename-33-logical-both-saved-caller.jpg)
![両方を保存して別起動した Caller。Trigger と Properties が LeadTag を復元](figures/tree-rename-34-logical-both-saved-reopened.jpg)
![D を展開した Tree で End。最後に見えている LeadTag が選択された](figures/tree-rename-35-keyboard-end-reopened.jpg)
![Enter で保存済み LeadTag を開いた状態。親タイトルと Segment Properties も LeadTag](figures/tree-rename-36-logical-target-reopened.jpg)

## 6. 保存済みのファイル識別子による再読込

参照元だけを保存した試験の Caller にある `jzfr` は32バイト。その先頭16バイトは `.pro` の `LIST file` にある **D-Lead.sgp** の `filh` の先頭16バイト（`39456ba6-dc18-4024-b52e-a7e2da5a8a1c`）と一致した。保存された論理名が食い違っていても、再起動で D が読み込まれた条件である。

同じ A、C、D、`.pro` を固定入力として採取し、A の `jzfr` の先頭16バイトだけを Project にない識別子へ置き換えた。**ファイル名、論理名、Segment の GUID、.pro は同じ**。別プロセスで開くと **Open 'LeadTag' Segment** が出た。ダイアログの一覧には D-Lead.sgp があり、キャンセルすると Caller に **Empty** が表示された。参照元のファイルを保存せず閉じたので、差し替えたバイト列は試験出力に残った。 [識別子16バイトの差し替え手順](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/make_file_id_probe.py) · [比較条件と識別子](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/file-id-probe.json) · [両ファイルと Project 文字列の照合](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/audit.json)

なお、識別子を変更していない対照入力を、最後の保存済み状態から同じプロセス内で再度読み込んだ際、白い子ウィンドウを描画する途中で原版が異常終了した。Windows の例外コードは12:48:08 JST の `0xc0000005` と12:48:11 の `0xc000041d`、モジュールは unknown、オフセットは `0x00a3df02`。この時点の A、C、D のハッシュは対照入力と一致。対照条件の成功は第5節の別起動で確認した。 [Windows の異常終了ログ](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/118-id-control-state.json)

![異常終了前の対照条件。子ウィンドウの内部は白いまま](figures/tree-rename-37-partial-control-crash-before.jpg)
![A の識別子を差し替えた条件で Open 'LeadTag' Segment が開く](figures/tree-rename-38-project-file-id-mismatch-dialog.jpg)
![識別子の差し替え条件でキャンセルすると第2小節に Empty](figures/tree-rename-39-project-file-id-mismatch-empty.jpg)

## 終了状態

27時点について、各3本の SGP と .pro（計108点）の採取物を照合した。試験用 Project のファイルは、両方を保存して別プロセスで確認した最後の状態に戻した。Project を閉じ、4項目の表示と応答中の1プロセスを確認した。 [照合手順](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/audit.py) · [照合結果](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/audit.json) · [最終プロセス](../../../work/original-gui/UI01-tree-rename/20261115T033721852Z/captures/127-final-process.json)

![最終状態。Project Tree は空で、View のチェックは4項目](figures/tree-rename-40-final-four-items.jpg)
