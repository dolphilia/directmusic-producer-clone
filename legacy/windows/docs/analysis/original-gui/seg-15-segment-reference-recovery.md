# SEG-13・15 Segment Trigger の参照先の改名・欠落・復元

2026-11-15 に Windows 11 25H2（ビルド26200.9974、96 DPI）上の DirectMusic Producer 5.3.0.900 の作業コピー（SHA-256 `c330bb2ca2c885f4157ec9dce060f64957e33e88192b6547630c2db5f1a65a22`）で確認した。親子ウィンドウは最大化し、本体画像は1280 × 752 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。画像の青い光は操作ツールの強調表示。選択や保存は停止中に行った。 [図版34枚と撮影時の操作](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/published-figures.json) · [実行ファイルと固定入力](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/run.json) · [Windows と DPI の記録](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/display-environment.json)

## 1. 参照が正常な状態

前回の別名保存試験の固定ファイルから **RefMoveStudy** を組んだ。Project Tree の物理ファイル行 `A-Caller.sgp` の下に **Caller**、`B-Target.sgp` の下に **Target** がある。A を開くと Segment Trigger 行の第2小節先頭に **Target** と出る。クリックすると文字が黒い選択背景上で反転し、行が薄黄色、位置線が赤になる。F11 で **Segment/Motif Trigger Properties** の Segment タブを開くと、Segment が **RefMoveStudy: Target**、Type は **Primary**、Start Time は Bar 2、Beat 1、Tick 0。

`A-Caller.sgp` の同イベントは3072クロック。保存した `DMRF` に **B-Target.sgp**、論理名 **Target**、GUID `6d5d032e-aad6-5d5a-853d-ec9a0535ba59` がある。論理名は Project Tree で .sgp 行の下に表示される名前。基準状態として **File > Save Project RefMoveStudy** を実行し、A の保存確認で **No All** を選んだ。閉鎖後に採取した `.pro` は1758バイトで、両方の物理ファイル名を含む。A と B の内容は初期ファイルと一致した。 [登録済み Project](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/16-registered-RefMoveStudy.pro) · [固定入力の作成手順](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/make_fixture.py)

![Project を展開した直後。A-Caller.sgp と B-Target.sgp](figures/segment-ref-01-baseline-tree.jpg)
![Caller の第2小節の Trigger。Segment は RefMoveStudy の Target](figures/segment-ref-02-baseline-reference.jpg)
![Save Project 実行時の確認。A-Caller.sgp と Yes、Yes All、No、No All、Cancel](figures/segment-ref-03-save-project-prompt.jpg)

## 2. 同じ Project フォルダー内でファイル名を変更

Project を閉じ、作業フォルダー内の B を **C-TargetRenamed.sgp** に改名した。Target のバイト列と、読込前の A と `.pro` は変更前と一致。File の履歴から再読込すると、Tree に C が現れる。A を開くと指定確認を挟まずエディターが表示された。Trigger のラベルは **Target**。F11 の候補には Caller と Target が出て、現在値は Target。C に展開用のプラスが現れた。

候補を選び直さず、Caller を通常保存すると、`DMRF` のファイル名は **C-TargetRenamed.sgp**。論理名と GUID は元と同じで、参照先のファイルも改名前と同一だった。 [改名操作と元ファイルのハッシュ](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/17-rename-on-disk.json) · [改名後に保存した Caller](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/27-renamed-saved-A-Caller.sgp)

![改名後に Project を再読込すると C-TargetRenamed.sgp が表示される](figures/segment-ref-04-same-folder-rename-tree.jpg)
![改名後に Caller を開く。第2小節に Target、C に展開用のプラス](figures/segment-ref-05-same-folder-rename-open.jpg)
![改名後の候補。Target が選ばれ、Caller も表示される](figures/segment-ref-06-same-folder-candidates.jpg)

## 3. Project 外に移したときのダイアログと取消し

改名試験を閉じて、A と `.pro` を登録済みの状態に戻した。Target は元の物理ファイル名 **B-Target.sgp** のまま、Project 外の **relocated/** へ移した。Producer を通常終了してから別プロセスを1件起動した。Project を開いた時点ではダイアログは出ず、Tree を展開すると **A-Caller.sgp** だけが表示された。A をダブルクリックした時点で、中央に **Open 'Target' Segment** が開いた。

| 部分 | 観測した表示 |
| --- | --- |
| タイトル | **Open 'Target' Segment**。引用符内は保存されていた論理名 |
| 左上 | ファイルの場所は試験用 Project の **RefMoveStudy** |
| ファイル一覧 | そのフォルダーにある A-Caller.sgp |
| 下部 | ファイル名欄は空、ファイルの種類は **Segment Files (*.sgt;*.sgp)** |
| 右下 | 開く(O)、キャンセルの順に縦並び |
| 寸法 | 501 × 306 px（本体幅1280 px時） |

![参照先を別フォルダーへ移した直後。Tree には A だけがある](figures/segment-ref-07-missing-tree.jpg)
![A を開くと、Timeline の前に Open 'Target' Segment が表示される](figures/segment-ref-08-missing-dialog.jpg)
![指定ダイアログの詳細。初期フォルダーと空のファイル名欄、ファイルの種類](figures/segment-ref-09-missing-dialog-controls.jpg)

**キャンセル**を押すと Caller が開き、第2小節の同じ位置に **Empty** が残る。Empty をクリックして選ぶと、他の選択中の Trigger と同じ背景、アクティブ行、赤い位置線が出る。F11 の Segment 欄は空で、**Primary** と Bar 2、Beat 1、Tick 0 は保持。候補は **RefMoveStudy: Caller** の1件。

Empty の右クリックでは Cut、Copy、Select All、Delete、Add Track(s)…、Delete Track(s)、Properties が有効。試験時の Clipboard では Paste が灰色で、Insert と Cycle Items も灰色。ファイル指定の項目は現れなかった。子ウィンドウの × で閉じてから、同じ Project の論理行 Caller をダブルクリックして開き直すと、Empty の状態が再び表示された。 [指定取消し直後の Caller ファイル](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/39-cancel-unwritten-A-Caller.sgp)

![キャンセル直後。空だった Timeline が開き、第2小節に Empty](figures/segment-ref-10-empty-on-cancel.jpg)
![Empty の個別 Properties。Segment 欄は空で、Primary と時刻を保持](figures/segment-ref-11-empty-properties.jpg)
![参照候補は RefMoveStudy の Caller のみ](figures/segment-ref-12-empty-dropdown.jpg)
![Empty の右クリックメニュー。Cut、Copy、Delete、Properties が有効](figures/segment-ref-13-empty-context.jpg)
![同じ Project 内で子ウィンドウを開き直すと、Empty のまま表示](figures/segment-ref-14-empty-child-reopened.jpg)

## 4. 元のファイルを戻す前に保存したかで結果が変わる

| 直前の操作 | Target を元のフォルダーと名前に戻して再読込 | ディスク上の A のイベント |
| --- | --- | --- |
| 指定をキャンセルし、Caller を保存せず Close Project | **Target** が戻り、F11 に **RefMoveStudy: Target** | A は欠落前と全バイト一致。 `DMRF` に B のファイル名・論理名・GUID が残る |
| 指定をキャンセルし、Empty の Caller を Ctrl+S して閉鎖 | B が Tree に戻り、Caller のイベントは **Empty** | 3072クロックの `sgih` は残る。 `DMRF` と `jzfr` がなくなる |
| Empty の F11 から、戻した **RefMoveStudy: Target** を明示的に選び、Caller を Ctrl+S | 選んだ時点で Timeline が Target に変わる | `DMRF` が復元され、B のファイル名、Target、元の GUID が入る |

元のパスに戻す操作はいずれも Project を閉じて実行した。Empty を保存した A は1164バイトで、元の1356バイトと異なる。手動で再指定したファイルも、参照の3値は元と一致し、ファイル全体の SHA-256 は元の値と異なった。 [保存せず閉じたときの Caller](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/49-missing-closed-unwritten-A-Caller.sgp) · [Empty を保存した Caller](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/61-empty-saved-A-Caller.sgp) · [手動で参照を戻した Caller](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/70-manual-rebound-A-Caller.sgp)

![保存せず閉じた後で Target を元の場所へ戻すと参照が復元](figures/segment-ref-15-restored-without-save.jpg)
![Empty のまま Ctrl+S した直後。第2小節のイベントは選択されたまま](figures/segment-ref-16-saved-empty.jpg)
![Empty を保存した後に B を元の場所へ戻す。Tree に B、Timeline は Empty](figures/segment-ref-17-empty-after-restoring.jpg)
![B を戻した後の候補には Target がある。現在値は空欄](figures/segment-ref-18-restored-target-choice.jpg)
![Target を候補から選ぶと、Timeline と Segment 欄がすぐに更新される](figures/segment-ref-19-manual-rebind.jpg)

## 5. ファイル指定で Project 外から復元

Target を再度 Project 外へ移し、**relocated/D-ExternalTarget.sgp** とした。Open 'Target' Segment のファイル名欄に外部ファイルの絶対パスを入力して **開く(O)**。Caller が開き、Tree に **D-ExternalTarget.sgp > Target** が追加された。外部と Project フォルダー内の両方に同名のファイルが存在した。

Project に追加されたファイルは1376バイト。1348バイトの外部ファイルと GUID、論理名、Sequence のイベント `evtl` が同じで、表示設定 `psqc` の SHA-256 は異なった。外部データには1920クロックの `play` を含む `LIST MARK` が1個あり、Project 内の保存ファイルには同じチャンクが2個あった。このケースでは複製後の発音は未確認。

Caller を通常保存すると、`DMRF` のファイル名は **D-ExternalTarget.sgp**、論理名と GUID は元どおり。Project を閉じ、外部の元ファイルを **CheckedSource.sgp** に再改名した。通常終了後に別プロセスで再読込すると、Caller が指定ダイアログを挟まずに開き、Tree に Project 内の D、Properties に Target が出る。A と Project 内の D は再起動前と全バイト一致した。 [外部指定の直後に両フォルダーにあったファイル](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/76-browse-files.json) · [外部ファイルを再改名した記録](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/84-hide-external-original.json) · [参照とファイルの照合](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/audit.json)

![ファイル名欄に relocated/D-ExternalTarget.sgp の絶対パスを入力](figures/segment-ref-20-external-path.jpg)
![外部ファイルを確定した直後。Tree に D と Target が増える](figures/segment-ref-21-external-imported.jpg)
![追加されたファイル行の Design Properties。1,376 bytes](figures/segment-ref-22-external-file-properties.jpg)
![外部指定から復元した Caller の参照。現在値は RefMoveStudy の Target](figures/segment-ref-23-opened-external-reference.jpg)
![外部ファイルを再改名した後、別プロセスで Project 内の D を使って再現した参照](figures/segment-ref-24-external-cold-reopen.jpg)

## 6. ファイル名・論理名・GUID の一致先を分けた場合

別の **RefIdentityStudy** を作り、各試行の前に A を初期バイトに戻した。Project を開き、先に A をダブルクリックした。A に記録された3値は `B-Target.sgp`、論理名 `Target`、元の GUID。選ばれたファイルは、Tree で展開用のプラスが付いた行、候補の現在値、Caller を保存した `DMRF` の3値から確認した。

| Project 内の条件 | Caller を開いた結果 | 保存された参照 |
| --- | --- | --- |
| B は元のファイル名と論理名が一致し、GUID が異なる。C は論理名と GUID が一致し、ファイル名が異なる | B が読み込まれた。候補に **RefIdentityStudy: Target** が同じ表記で2行並ぶ | `B-Target.sgp`、Target、B の GUID `e3ba65ab-6efc-5aad-9560-dc6a7b795bea` |
| B はファイル名だけ一致し、論理名は **Alternate**。C は論理名と GUID が一致 | C が読み込まれ、現在値は Target | `C-MatchingGuid.sgp`、Target、元の GUID |
| B はファイル名だけ、C は GUID だけ、D は論理名だけ一致 | D が読み込まれた。候補は Alternate、Caller、GuidOnly、Target。現在値は Target | `D-MatchingName.sgp`、Target、D の GUID `e6657302-4223-589f-91c7-0f2bb9b71403` |
| 直前の条件から D を Project 外へ移動。B はファイル名だけ、C は GUID だけ一致 | **Open 'Target' Segment** が表示。C を指定すると Tree と Trigger が GuidOnly を表示 | `C-MatchingGuid.sgp`、GuidOnly、元の GUID |

論理名が一致すると、GUID が異なる場合でも自動で採用される例があった。論理名の一致先が Project 内にない条件では、ファイル名だけの候補と GUID だけの候補があっても手動指定画面が出た。C を手動指定した後に Project を読み直すと、Trigger は GuidOnly を表示し、保存内容は直前と同じだった。先行読込と別 Project は、候補の自動選択、閉鎖確認、保存されたファイル識別子を別の試験で照合した。 [候補と条件の作成手順](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/make_identity_study.py) · [各条件で保存された3値の照合](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/audit.json) · [先行読込と別 Project の参照](seg-15-reference-project-order.md)

![論理名と元のファイル名が一致する B が読み込まれた状態](figures/segment-ref-25-same-logical-load.jpg)
![候補に同じ表示名の Target が2つ並ぶ](figures/segment-ref-26-same-logical-options.jpg)
![B の論理名を Alternate とした場合。C の Target が現在値](figures/segment-ref-27-filename-only-competing.jpg)
![ファイル名、GUID、論理名の一致先を分けた入力を開いた Tree](figures/segment-ref-28-separate-match-tree.jpg)
![論理名だけ一致する D の Target が選ばれ、GuidOnly も候補に表示](figures/segment-ref-29-separate-match-selected.jpg)
![論理名一致候補を外すと、Project 内に C があってもファイル指定が開く](figures/segment-ref-30-guid-alone-prompts.jpg)
![GUID が一致する C-MatchingGuid.sgp を一覧から選んだ状態](figures/segment-ref-31-guid-manual-selection.jpg)
![手動指定後。Tree と Segment 欄に GuidOnly](figures/segment-ref-32-manual-guid-resolved.jpg)
![Project を読み直すと GuidOnly が同じ第2小節に表示](figures/segment-ref-33-manual-guid-reopened.jpg)

Project に保存されたファイル識別子が参照の `jzfr` と一致する場合は、保存された論理名が食い違っていても参照先を開けることを別の試験で確認した。その `jzfr` の先頭16バイトだけを不一致にすると、ファイル指定画面が出た。 [Project Tree の名前変更と識別子の試験](ui-01-tree-rename.md)

## 照合と終了状態

調査中の .sgp 84点と .pro 33点を採取した。固定入力のハッシュ、参照が消えた際のチャンク、各条件で選ばれたファイル名・論理名・GUID、再起動の前後を照合した。終了時は両 Project を閉じ、Producer は応答中の1プロセス。View のチェックは冒頭の4項目。 [参照の照合手順](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/audit.py) · [保存データの照合結果](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/audit.json) · [終了時のプロセス](../../../work/original-gui/SEG-15-missing-segment/20261115T031537004Z/captures/133-final-process.json)

![調査終了時の空の Project Tree と View の4チェック](figures/segment-ref-34-final-view.jpg)
