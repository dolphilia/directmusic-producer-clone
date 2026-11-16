# SEG-13 Segment の別名保存と Project の閉鎖

2026-11-15 に DirectMusic Producer 5.3.0.900 の作業コピーで採取。画面は最大化 1280 × 752 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目をオンにした。画像42枚と、ダイアログの座標・大きさを含む撮影記録を対応させた。 [図版と撮影記録の対応](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/published-figures.json) · [試験入力と実行ファイル](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/run.json)

## 試験用 Project

| Project | 入力と役割 |
| --- | --- |
| SaveAsStudy | `A-Caller.sgp` の論理名は Caller。第2小節頭の Primary Segment Trigger から `B-Target.sgp` の Target を参照する。別名保存と個別の閉鎖分岐を試した |
| CloseStudy | `A-First.sgp` と `B-Second.sgp` は別々の GUID を持つ。両方の Info の Subject を編集して一括保存と一括破棄を試した |
| GuidReload | SaveAsStudy の Project 内別名保存直後の3ファイルを複製した。B と C は保存済み GUID と論理名が同じ状態で開始した |

固定入力は各 Project の `inputs/`、原版で操作したファイルは `session/`、Project 外の別名保存先は `exports/` にある。ここでいう論理名は Project Tree で .sgp ファイル行の下に表示される Segment 名。画面の Subject によって保存対象を識別し、採取時点ごとに SHA-256、RIFF の `guid`、`UNAM`、`USBJ`、Sequence のイベント、Trigger の参照を照合した。 [3種類の試験入力の作成手順](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/prepare_fixture.py) · [CloseStudy の作成](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/prepare_close_fixture.py) · [GuidReload の作成](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/prepare_guid_fixture.py) · [保存ファイルの照合](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/audit.json)

## 1. Save As… を開くまで

1. Project を開き、未読込の `B-Target.sgp` ファイル行を右クリックした。先頭の Save、**Save As…**、Revert to Saved、Runtime Save As… は灰色。
2. Caller を開くと第2小節の Trigger に **Target** が表示された。イベントを選び F11 で開く Segment/Motif Trigger Properties では **SaveAsStudy: Target**、Primary、Bar 2、Beat 1、Tick 0。
3. この状態で折り畳まれた B のファイル行をダブルクリックすると配下の Target が選択され、Transport が B に変わった。エディターのタイトルは Caller のまま。続けて配下の Target をダブルクリックするとエディターが Target に切り替わった。
4. Target の論理行を選び、F11 の Info で Subject に `SaveAsDraft` を入力して Tab で確定した。ファイル行を右クリックすると **Save B-Target.sgp**、**Save As…**、**Revert to Saved**、**Runtime Save As…** が有効になった。ファイル行を選んで F11 を押した場合は Design と Runtime を含む Segment File Properties が開いた。

![未読込の B-Target.sgp の右クリックメニュー。保存関連4項目が無効](figures/seg-save-as-01-unloaded-menu.jpg)
![Caller の第2小節の Primary Trigger。参照先は SaveAsStudy の Target](figures/seg-save-as-02-initial-reference.jpg)
![読込済みの B のファイル行を展開。タイトルは Caller、Transport は B](figures/seg-save-as-03-loaded-file-expanded.jpg)
![配下の Target を開いた状態。タイトルと Transport が Target](figures/seg-save-as-04-target-editor.jpg)
![Target の Info。Subject を SaveAsDraft に編集](figures/seg-save-as-05-subject-edit.jpg)
![読込済みの B の右クリックメニュー。Save As… が有効](figures/seg-save-as-06-loaded-menu.jpg)

## 2. 取消し、同じフォルダー、別フォルダー

B のファイル行メニューから **Save As…** を選ぶと、日本語の標準ダイアログ **名前を付けて保存** が中央に開く。撮影時の寸法は501 × 306 px。初期フォルダーは `SaveAsStudy`、ファイル名欄は `B-Target.sgp` が全選択、ファイルの種類は **Segment Files (*.sgp)**。下端右に **保存(S)** と **キャンセル** が縦に並ぶ。

![名前を付けて保存の初期状態。元のファイル名が選択されている](figures/seg-save-as-07-default-picker.jpg)

### 入力してから取り消す

ファイル名を `Z-Cancel.sgp` に変えて **キャンセル**。ダイアログが閉じ、Project Tree の既存の行に戻った。Project フォルダーに入力した名前のファイルはなく、A と B の採取バイトは直前と一致した。Target の論理行を選んで Info を開き直すと未保存の `SaveAsDraft` が残っていた。

![Z-Cancel.sgp を入力した保存ダイアログ](figures/seg-save-as-08-cancel-name.jpg)
![取消し後に Target の Info を再表示。Subject は SaveAsDraft](figures/seg-save-as-09-cancel-subject.jpg)

### Project と同じフォルダーに保存する

同じメニューで `C-LocalCopy.sgp` を入力して **保存(S)**。Project Tree に同名のファイル行と配下の **Target** が増え、青い選択が C の配下に移った。Transport は **C-LocalCopy.sgp: Target**。元の B とその配下の Target がツリーに残った。Copy 側の Info も、B に選択を戻したときの Info も `SaveAsDraft`。採取した B のファイルは試験前のままで、C には画面上の Subject が保存された。この時点の Window メニューにある子ウィンドウは Target と Caller の2件だった。

![Project フォルダーのまま C-LocalCopy.sgp を入力](figures/seg-save-as-10-local-name.jpg)
![同じフォルダーへの保存直後。B と C の子は Target、選択と Transport は C](figures/seg-save-as-11-local-result.jpg)
![C の論理行で開いた Info。Subject は SaveAsDraft](figures/seg-save-as-12-copy-subject.jpg)
![元の B の論理行に戻した Info。未保存の SaveAsDraft が残っている](figures/seg-save-as-13-original-subject.jpg)

### Project フォルダー外に保存する

B で追加の文字列を入力し、同じダイアログのファイル名欄に `exports/D-Outside.sgp` の絶対パスを指定して保存した。B のファイル行の選択と Transport が維持され、Tree のファイル行は A、B、C のままだった。別フォルダーの D には、保存時点の Subject と Sequence のイベントが入った。Subject 欄では Ctrl+A で既存文字列が選択されず、末尾に入力が入ったため、D の実際の値は `SaveAsDraftExternalDraft`。

![ファイル名欄に Project 外の絶対パスを指定した状態](figures/seg-save-as-14-external-path.jpg)
![別フォルダーへの保存直後。Project Tree に D の行が増えていない](figures/seg-save-as-15-external-result.jpg)
![2回の別名保存後の Window メニュー。Target と Caller の2件](figures/seg-save-as-16-window-list-after-save.jpg)

| 採取時点 | ファイル | 論理名 | ディスク上の Subject | ディスク上の GUID |
| --- | --- | --- | --- | --- |
| 試験前から閉鎖後まで | B-Target.sgp | Target | 空欄 | `6d5d032e-aad6-5d5a-853d-ec9a0535ba59` |
| Project 内に保存した直後 | C-LocalCopy.sgp | Target | `SaveAsDraft` | B と同じ |
| 別フォルダーに保存した直後 | D-Outside.sgp | Target | `SaveAsDraftExternalDraft` | B と同じ |
| C の論理名を編集して通常保存した直後 | C-LocalCopy.sgp | CopyLogical | `SaveAsDraft` | `c102782c-5627-4393-b6c4-c05b184fafa9` |

C と D の Sequence イベントは全採取点で B と同一。同じフォルダーと別フォルダーへの保存直後には、既存の `SaveAsStudy.pro` はバイト単位で一致した。後述の Project 閉鎖後には `.pro` が更新され、再読込の Tree に C が現れた。 [操作ごとの Segment と Project ファイルの照合](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/audit.json)

## 3. コピーの編集、参照、GUID

### コピーの論理名を変更して通常保存

C の論理行の Segment Properties で Name を `CopyLogical` に変更した。入力欄で Home、Shift+End で既存値を選択し、文字を入力して Tab で確定。Tree の子の表示が更新された。C の**ファイル行**を右クリックして **Save C-LocalCopy.sgp** を実行すると、その名前と B と異なる GUID が C に保存された。この区間で Edit GUID… は操作していない。別名保存直後と通常保存直後の間で GUID が変化した時点を示す採取はない。同区間で Sequence の `psqc` の先頭値は0から1に変わり、C を再読込すると Sequence は折り畳まれていた。

![ファイル名は C-LocalCopy.sgp のまま、論理名が CopyLogical](figures/seg-save-as-17-logical-name.jpg)
![C のファイル行から通常保存する操作](figures/seg-save-as-18-copy-save-menu.jpg)

Caller の Trigger を選び直すと参照先は Target のまま。候補リストには Caller、CopyLogical、Target があり、Target が選択されていた。Caller を通常保存しても、この時点のファイルは試験前の保存済み Caller と同一だった。第2小節頭の `DMRF` は `file` が `B-Target.sgp`、`name` が `Target`、`guid` が B のディスク上の GUID。別プロセスで C を先に開き、その後に Caller を開いた場合も Trigger に Target が表示され、B を含む3つの子ウィンドウを開けた。

![参照候補に CopyLogical が加わり、選択には Target が残る](figures/seg-save-as-19-trigger-candidates.jpg)
![別プロセスで CopyLogical を先に開いた後も Caller の参照は Target](figures/seg-save-as-20-reference-after-restart.jpg)

### 同じ GUID の保存ファイルを開く順序

`GuidReload` は B と C を、C の別名保存直後の内容から作り直した Project。Caller を開かず、C → B の順でファイル行をダブルクリックした。どちらも Segment エディターが開き、Window メニューには **Segment: Target** が2件並んだ。Tree の各論理行を選んで **F11 > Info > Edit GUID…** を開くと、先に開いた C はファイル上の GUID を保持していた。後から開いた B はその時点で `f4ab6315-26c8-4490-8c99-f1e9ad7ea046`。B の読込後に選び直した C の画面も元の GUID を表示した。

Edit Guid は値が未変更の状態で OK が灰色、Cancel および Create New GUID が有効。2文書とも Cancel でダイアログを閉じた。子ウィンドウを閉じてから Project を閉じると、B を対象に変更確認が出た。No All で閉じた後、入力と作業用の B、C のファイルはバイト単位で一致し、両方とも元の GUID だった。画面上の変更とディスク上の確定は、別々の時点で観測された。逆順と、両方の論理名が同じ状態で Caller の参照先を識別する試験は残る。 [重複 GUID の固定入力](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/guid-run.json) · [閉鎖後の両ファイルの照合](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/audit.json)

![両方を開いた後の C の Edit Guid。ファイルと同じ 6D5D032E から始まる値](figures/seg-save-as-21-guid-copy.jpg)
![後から開いた B の Edit Guid。F4AB6315 から始まる値](figures/seg-save-as-22-guid-original.jpg)
![Window メニューに同名の Target が2件表示される](figures/seg-save-as-23-guid-window-list.jpg)
![GUID を画面で調べた後、Project を閉じると B の保存確認が出る](figures/seg-save-as-24-guid-close-warning.jpg)

## 4. Close Project の確認と選択結果

### ファイルを個別に扱う場合

A の Subject に `KeepOnYes`、B に `DiscardOnNo` を入力し、どちらも Tab で確定した。Caller がエディターでアクティブ、Transport では B を選択した状態で File メニューを開くと、保存項目は **Save A-Caller.sgp** と **Save A-Caller.sgp As…**。Project 操作の並びに **Close Project SaveAsStudy** がある。

**Close Project SaveAsStudy** を選ぶと、中央に警告アイコン付きの DirectMusic Producer ダイアログ（462 × 116 px）が開く。中央上寄りに `The Segment 'A-Caller.sgp' has been modified. Save changes?`、下に左から **Yes、Yes All、No、No All、Cancel**。最初に表示された時点では Yes に既定ボタンの枠がある。背後に Timeline と Tree が見える。

![Caller を表示中の File メニュー。保存対象は A、Transport は B](figures/seg-save-as-25-file-menu.jpg)
![1件目の閉鎖確認。物理ファイル名 A-Caller.sgp と5つのボタン](figures/seg-save-as-26-first-close-warning.jpg)

| 1回の Close Project で選んだ順 | 直後の画面 | 保存ファイルと編集内容 |
| --- | --- | --- |
| A の確認で **Cancel** | Tree とエディターが残る | A、B とも採取バイトは直前と同じ。Info を開き直すと両方に未保存の Subject が残る |
| A の確認で **Yes**、次の B の確認で **Cancel** | A の次に B の確認が出る。B で取り消すと Project は開いたまま | B の確認が表示された時点で A は書込み済み。B の取消し後も A の `KeepOnYes` がディスクに残る。B は試験前と同じ |
| 前の操作のあと、再び Close Project。B の確認で **No** | B の確認から始まり、選択後は空の Tree と灰色の作業領域 | A は先に保存した内容のまま。B は試験前と同じ。再読込した A には `KeepOnYes` があり、B の Subject は空欄 |

![1件目で Cancel を選んだ後の Caller。KeepOnYes が残る](figures/seg-save-as-27-cancel-caller.jpg)
![1件目で Cancel を選んだ後の Target。DiscardOnNo が残る](figures/seg-save-as-28-cancel-target.jpg)
![A で Yes を選んだ後に出る B の確認。この時点で A は書込み済み](figures/seg-save-as-29-after-yes-next-warning.jpg)
![2件目で Cancel を選んだ後。Project とエディターが開いている](figures/seg-save-as-30-cancel-after-yes.jpg)
![再試行の B で No を選び、Project を閉じた直後](figures/seg-save-as-31-after-no.jpg)
![再読込した Caller の Info。KeepOnYes が復元された](figures/seg-save-as-32-caller-reopened.jpg)
![再読込した Target の Info。Subject は空欄](figures/seg-save-as-33-target-reopened.jpg)

### 2件を一括で扱う場合

別の `CloseStudy` を開き、First と Second の Info を編集して試した。各試行とも最初の確認は `A-First.sgp` で、ボタンを選択すると続くファイルの個別確認を表示せずに Project が閉じた。

| 1件目で選んだボタン | 入力した Subject の順 | 保存結果 | 再読込した Subject |
| --- | --- | --- | --- |
| **No All** | `FirstDiscardAll`、`SecondDiscardAll` | 両ファイルは編集前と同じ | 両方空欄 |
| **Yes All** | `FirstStoredAll`、`SecondStoredAll` | 両方に入力値を保存。各 Sequence イベントは編集前と一致 | `FirstStoredAll`、`SecondStoredAll` |

![No All を選ぶ前の1件目の確認。対象は A-First.sgp](figures/seg-save-as-34-no-all.jpg)
![No All の後に開き直した First。Subject は空欄](figures/seg-save-as-35-no-all-first-reopened.jpg)
![No All の後に開き直した Second。Subject は空欄](figures/seg-save-as-36-no-all-second-reopened.jpg)
![Yes All を選ぶ前の1件目の確認。対象は A-First.sgp](figures/seg-save-as-37-yes-all.jpg)
![Yes All の後に開き直した First。Subject は FirstStoredAll](figures/seg-save-as-38-yes-all-first-reopened.jpg)
![Yes All の後に開き直した Second。Subject は SecondStoredAll](figures/seg-save-as-39-yes-all-second-reopened.jpg)

## 5. 異常終了時の状態と復旧

| 発生時刻（JST） | 直前の操作と観測 | Windows のイベント | 復旧後 |
| --- | --- | --- | --- |
| 11:34:31 | SaveAsStudy を再読込し、Caller を表示中に Target の Properties で Start at の Bar スピンを操作。続けて Caller の論理行を選ぼうとした時点でプロセスが終了 | `SEGMEN~1.OCX`、`0xc0000005`、オフセット `0x00017477` | 再起動後の保存済み3ファイルと外部の D は、No で閉じた時点と同一 |
| 11:39:15〜19 | Yes All を済ませた CloseStudy を開き直して両方の Subject を確認。その後、新たに Close Project を選ぶと、Tree から First が消えて Second が残る途中でプロセスが終了 | `KERNELBASE.dll`、`0xe06d7363` に続いて `0xc000041d` | 再起動後の2ファイルは Yes All 直後と同一 |

1件目の時点で、B と C の保存済み GUID は別々だった。最初の観察メモは Save As… 直後のファイルと異常終了時の保存済みファイルを混同していた。修正後の時系列は第2節の表のとおり。両件とも原因と再現条件は未特定。 [1件目の Windows イベント](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/captures/87-fault-event.json) · [2件目の Windows イベント](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/captures/126-close-study-fault.json)

![1件目の異常終了の直前。Caller 表示中に Target の Start at の Bar スピンを操作](figures/seg-save-as-40-start-bar-before-fault.jpg)
![2件目の異常終了の直前。再読込した CloseStudy の閉鎖途中](figures/seg-save-as-41-close-before-fault.jpg)

再起動は前の Producer の終了を確認してから1回ずつ実行した。最終確認では Project は閉じ、Producer は応答中の1プロセス。View は冒頭の4項目のみオン。ファイル照合は16採取点の .pro と51個の .sgp スナップショット、および GuidReload の閉鎖後の .sgp 3個を対象とした。 [ファイルの照合手順](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/audit.py) · [ファイルの照合結果](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/audit.json) · [終了時のプロセス確認](../../../work/original-gui/SEG-13-save-as-close/20261115T022337753909Z/captures/178-guid-final-process.json)

![最終状態。空の Project Tree と View のチェック4項目](figures/seg-save-as-42-final-view.jpg)

既存ファイルへの別名保存は後続試験で、確認での取消し、上書き先の読込状態、画面とディスクの GUID、再読込後の旧参照を照合した。参照先を改名・移動したときの指定ダイアログ、保存の有無による復元差、名前と GUID が競合する例も別の試験で照合した。 [既存ファイルへの別名保存](seg-13-save-as-existing.md) · [Segment 参照の復元](seg-15-segment-reference-recovery.md)

Tree の改名では、Caller と参照先の保存順とファイル識別子の効果を照合した。 [Tree の選択と名前変更](ui-01-tree-rename.md)

貼り付けの履歴については、Sequence の再起動後と Marker の Project 再読込後に Undo と Redo が無効であることを別の試験で確認した。 [貼り付けと履歴の再読込](seg-15-cross-group-paste.md)
