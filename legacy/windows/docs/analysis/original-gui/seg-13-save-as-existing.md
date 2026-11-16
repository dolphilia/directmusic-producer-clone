# SEG-13 既存の Segment ファイルへの別名保存

DirectMusic Producer 5.3.0.900 の原版コピーで、**File → Save B-Target.sgp As…** から既存の設計用 Segment（.sgp）を指定した。同じ Project 内で未読込のファイル、開いているファイル、Project 外のファイル、保存元自身を比較した。調査時は Project Tree、Standard Toolbar、Status Bar、Transport Controls を表示し、倍率を x50% にした。 [新規ファイル名での別名保存と Project の閉鎖](seg-13-save-as-close.md)

## 試験の初期状態

試験ごとに SaveAsStudy の作業コピーを用意した。A の第2小節にある Segment Trigger は C の物理名・論理名・GUID を保持する。B と C の Sequence イベントは同じ内容で、上書きと再読込の識別には論理名、Subject、GUID を用いた。

| Project Tree のファイル行 | 論理名 | 保存済み Subject | 保存済み GUID |
| --- | --- | --- | --- |
| A-Caller.sgp | Caller | 空欄 | `f47cbd7f-5057-52f2-940a-0b496f11d4de` |
| B-Target.sgp | Target | 空欄 | `6d5d032e-aad6-5d5a-853d-ec9a0535ba59` |
| C-LocalCopy.sgp | CopyLogical | SaveAsDraft | `c102782c-5627-4393-b6c4-c05b184fafa9` |

B を開き、Tree の論理行 **Target** を選んで F11 の **Info** タブを開く。Subject にケース固有の文字列を入れて Tab で確定する。別名保存を開始するまで B の変更は画面上に保持した。 [凍結入力とハッシュ](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/fixture.json)

## 1. ファイルの指定と取消し

1. B の Segment エディターで **File** を開き、**Save B-Target.sgp As…** を選ぶ。Project Tree のファイル行にも入口があり、前回はそちらから新規ファイル名で保存した。今回の上書き6ケースは File メニューを使用した。
2. **名前を付けて保存** は 501 × 306 px。初期フォルダーは SaveAsStudy。ファイル名欄の **B-Target.sgp** が選択状態で、種類は **Segment Files (*.sgp)**。右下に **保存(S)** と **キャンセル** が縦に並ぶ。
3. **C-LocalCopy.sgp** を入力して **保存(S)** を押すと、別のモーダル **名前を付けて保存の確認**（362 × 128 px）が開く。文言は「C-LocalCopy.sgp は既に存在します。 上書きしますか?」。下段に **はい(Y)** と **いいえ(N)** が並び、いいえに青い枠が付く。撮影時はスクリーンキーボードが確認の上部に重なったため、タイトルと文言はアクセシビリティの記録で照合した。 [上書き確認のテキスト](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LocalNo-confirm-visible-a11y.json)
4. **いいえ** を押すと確認だけが閉じ、ファイル名欄に **C-LocalCopy.sgp** が残る。キーボードフォーカスは **保存(S)** に戻る。**キャンセル** を押すと保存ダイアログが閉じ、Tree の **B-Target.sgp** ファイル行が選択され、B のエディターと Transport の **B-Target.sgp: Target** が表示される。
5. **Target** の論理行で Info を開き直すと Subject に **IncomingLocalNo** が残る。いいえとキャンセルの直後は、3つの .sgp と .pro がすべて操作前とバイト単位で一致。Close Project の確認は B を対象に表示され、**No All** で終了すると3つの .sgp は操作前と一致した。 [「いいえ」直後のフォーカス](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LocalNo-after-no-a11y.json) · [キャンセル直後の選択](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LocalNo-after-cancel-a11y.json)

![File メニューの Save B-Target.sgp As…](figures/seg-save-existing-01-file-menu.jpg)

![初期状態の保存ダイアログ。B-Target.sgp が全選択](figures/seg-save-existing-02-picker.jpg)

![上書き確認のボタン。右の「いいえ」に青枠](figures/seg-save-existing-03-confirm-buttons.jpg)

![「いいえ」から保存ダイアログに戻り、C-LocalCopy.sgp が入力欄に残る](figures/seg-save-existing-04-no.jpg)

![キャンセル後。Tree は B のファイル行を選択し、B のエディターを表示](figures/seg-save-existing-05-cancelled.jpg)

![キャンセル後の B の Info。未保存の IncomingLocalNo が残る](figures/seg-save-existing-06-cancelled-subject.jpg)

## 2. 同じ Project 内で、未読込の C に上書き

1. C のファイル行が折りたたまれ、論理行が未表示の状態で、B の Subject を **IncomingLocalYes** にする。C を指定して上書き確認で **はい** を押す。
2. 保存ダイアログが閉じて C が展開され、論理行 **Target** を選択する。Transport は **C-LocalCopy.sgp: Target** に切り替わる。タイトルは **[Segment: Target]** のままで、B と C の両方の下に **Target** が表示される。
3. 直後に変化したディスク上のファイルは C のみ。C の論理名は **Target**、Subject は **IncomingLocalYes**、保存 GUID は B の `6d5d032e-aad6-5d5a-853d-ec9a0535ba59`。C のエディターで **Edit GUID…** を開くと、このセッションでは `71ff1434-a289-44e4-a22d-972fd4792eb1` が表示された。
4. B の論理行を選び直すと、Info の Subject は **IncomingLocalYes**、画面上の GUID は B の保存値と同じ。B のファイルは空欄の Subject のまま。C の GUID ダイアログも B の GUID ダイアログも Cancel で閉じた。
5. Project の閉鎖で C が保存確認の対象になった。**No All** で閉じると、ディスク上の B と C はどちらも B の保存 GUID を保持していた。 [上書き後の Tree とフォーカス](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LocalYes-after-yes-a11y.json)

![未読込の C へ上書き直後。C の論理行が選択され、Transport も C に切り替わる](figures/seg-save-existing-07-unloaded-yes.jpg)

![上書き直後の C の Info に IncomingLocalYes](figures/seg-save-existing-08-unloaded-c-subject.jpg)

![上書き直後に C の Edit Guid に表示された GUID](figures/seg-save-existing-09-unloaded-c-live-guid.jpg)

![上書き後に B の Info を開くと、画面には IncomingLocalYes が残る](figures/seg-save-existing-10-unloaded-b-subject.jpg)

### 別プロセスで開く順序と Caller の参照

Producer を終了し、起動し直して C を最初に開くと、C の Info は **IncomingLocalYes**、GUID はディスクに保存した B 由来の値だった。続いて A を開くと、古い論理名がタイトルに入った **Open 'CopyLogical' Segment** が表示された。C のファイルは同じフォルダー・同じ物理名で存在し、すでに開いていた。ダイアログで **C-LocalCopy.sgp** を明示的に選び **開く** を押すと、Caller の第2小節のセルは **Target** と描画され、F11 の Segment 欄は **SaveAsStudy: Target**、Start Time は **2 / 1 / 0** と表示された。

その後で B を開くと、B の画面上の GUID は `5c325fe9-beb3-4255-830f-5ac1cde68b4f` に変わった。A を対象とする閉鎖確認で **No All** を選んだ。保存済み A の参照は初期値の C の旧 GUID・旧論理名・同じ物理名のままで、B・C の保存済み GUID はいずれも上書き直後の値。試験では、同じ保存 GUID を持つ2文書のうち、B が既に開いていたときは C の画面上の GUID が変わり、別起動で C を先に開いたときは後から開いた B の画面上の GUID が変わった。 [参照ファイルの指定直後](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LocalYes-A-manual-result-0.jpg) · [参照更新の閉鎖確認](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LocalYes-reopen-close-prompt-a11y.json)

![別起動で先に開いた C の GUID。保存ファイルと一致](figures/seg-save-existing-11-c-reopen-guid.jpg)

![Caller を開くと旧論理名 CopyLogical の参照先を求めるダイアログが出る](figures/seg-save-existing-12-caller-picker.jpg)

![C を明示指定した後の第2小節の Trigger Properties](figures/seg-save-existing-13-caller-trigger.jpg)

![C の後で開いた B に表示された別の GUID](figures/seg-save-existing-14-b-reopen-guid.jpg)

## 3. C を開いたまま上書き

どちらのケースも先に C を開き、続いて B を開いた。B から C に **はい** で上書きすると、ダイアログが閉じ、前面と Transport は **B-Target.sgp: Target** のまま。Tree の C の論理行は **CopyLogical** のまま表示された。C のディスク上のファイルには上書きの時点で B の論理名・Subject・GUID が書かれていた。

| 上書き前の C のエディター | 上書き直後の C の Info | 上書き直後のディスク上の C | Project 閉鎖後のディスク上の C |
| --- | --- | --- | --- |
| 開いて変更なし | CopyLogical / SaveAsDraft | Target / IncomingLoadedYes / B の GUID | 保存確認が出ず、Target / IncomingLoadedYes / B の GUID を保持 |
| 開いて未保存の編集あり | CopyLogical / ResidentDraft / C の旧 GUID | Target / IncomingLoadedDirty / B の GUID | C の確認で **Yes** を押すと CopyLogical / ResidentDraft / C の旧 GUID を保存 |

編集中だったケースでは、C の確認で **Yes** を選ぶと Project が閉じた。B に対する確認は出ず、B のディスク上の内容は操作前と一致した。別プロセスで C を開き直し、**CopyLogical**、**ResidentDraft**、旧 GUID を画面で再確認した。 [編集中の C に対する閉鎖確認](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LoadedDirty-close-prompt-a11y.json) · [別起動で開いた C の GUID](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LoadedDirty-C-reopen-guid-2.jpg)

![変更なしで開いていた C の Info。上書き直後も SaveAsDraft](figures/seg-save-existing-15-loaded-clean.jpg)

![編集中の C に上書き直後。Tree の C は CopyLogical のまま](figures/seg-save-existing-16-loaded-dirty.jpg)

![編集中の C の Info。上書き直後も未保存の ResidentDraft](figures/seg-save-existing-17-loaded-dirty-live.jpg)

![閉鎖時に C を保存した後、別起動の Info に ResidentDraft が復元](figures/seg-save-existing-18-loaded-dirty-reopened.jpg)

## 4. 外部フォルダーと保存元自身

| 指定した保存先 | 確認と結果 | 保存先のファイル内容 |
| --- | --- | --- |
| 同じ Project の外にある既存の `Outside/Outside.sgp` | 絶対パスを入力。「いいえ」では入力を保持して保存画面に戻り、外部ファイルも Project 側の4ファイルも一致。再度 **保存(S)** を押し「はい」を選ぶと、Tree に Outside は追加されず、B のエディターと Transport を表示し続けた | **Target** / **IncomingExternal** / B の GUID。Project 内の3つの .sgp は操作前と一致 |
| 保存元自身の **B-Target.sgp** | 初期ファイル名のまま **保存(S)** を押すと「B-Target.sgp は既に存在します。 上書きしますか?」と表示。「はい」で B の表示を維持 | **Target** / **IncomingSelf** / B の GUID。A と C は操作前と一致 |

どちらも Project の閉鎖時に保存確認は出なかった。外部コピーと保存元自身の論理名・Subject・GUID は閉鎖後のファイルから照合した。 [外部保存で「いいえ」を選んだ直後](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/External-after-no-a11y.json) · [保存元自身への確認テキスト](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/Self-existing-confirm-a11y.json)

![外部ファイルの上書き後。Tree に Outside は追加されず、B の表示を維持](figures/seg-save-existing-19-external.jpg)

![保存元 B 自身への上書き後。B のエディターと Transport を表示](figures/seg-save-existing-20-self.jpg)

## ファイル照合と終了状態

- 6ケース・171ファイルを照合した。各ケースとも上書き確認の表示時点では全ファイルが入力と一致。「はい」の直後は指定した .sgp だけが変化した。Project ファイルは確認・確定の段階では一致し、Project を閉じた段階で全ケースで変化した。RIFF 内の `open` 一覧を比較するとエディター状態の更新を確認できる。 [照合コード](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/audit_existing_save.py) · [時点別の SHA-256、論理名、Subject、GUID](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/audit.json)
- LocalYes の初回は、直前の試験 Project を閉じたのと同じプロセスで別の Project を開き、B のファイル行を開いた後に異常終了した。保存ダイアログには到達していなかった。Windows イベント 1000 に `SEGMEN~1.OCX`、例外コード `0xc0000005`、オフセット `0x0002b8a5` が記録された。単一起動を確認して再起動し、同じ試験で上書き確認時の4ファイルが凍結入力と一致することを確認して続行した。異常終了の発生条件は未特定。 [障害時の直前画面](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LocalYes-source-open-0.jpg) · [Windows の障害記録](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/LocalYes-exit-events.json)
- 画面は21枚を掲載した。各起動前に前の Producer の終了を確認した。最後は元の原版コピー1件を最大化し、Project を閉じた状態で x50% に戻した。 [画像寸法とハッシュ](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/published-figures.json) · [終了時のプロセス](../../../work/original-gui/SEG-13-save-as-existing/20261116T021930861Z/captures/99-original-processes.json)

![最終確認の View。Project Tree、Standard Toolbar、Status Bar、Transport Controls のみオン](figures/seg-save-existing-21-view.jpg)
