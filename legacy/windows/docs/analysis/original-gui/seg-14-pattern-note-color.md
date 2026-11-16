# SEG-14　Pattern Part の Note Color とリンク中の選択

[調査計画](README.md) · [Pattern Part の別表示とリンク](seg-14-pattern-part.md) · [音域と新規ノートの既定値](seg-14-pattern-part-defaults.md) · [比較素材と出自](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/fixture.json) · [原版保存から抽出した値](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/states.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。全景1280×752 px、Pattern Track Properties 391×200 px。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。青い光と太い黒矢印は操作ツールの表示。

## Note Color を開く

6小節、1/4、100 BPM の内蔵 Pattern で、Variation 1 にノート6件。**ColorStudy** で操作し、同じノートを持つ **ColorControl** を対照にした。PChannel 11 のヘッダーを選び、**F11 > Part**。中央下の **Note Color** に **Unselected...** と **Selected...** の2ボタンが縦に並ぶ。Properties の左上を原点とするとボタンの中央付近は (191, 172) と (191, 192)。

ボタンを押すと **色の設定**（261×372 px）。**基本色** は8列×6段、**作成した色** は8列×2段で、下端に **OK／キャンセル** がある。**色の作成(D) >>** で幅531 pxに広がる。右に色合いと鮮やかさの面、明るさの縦帯、色見本、HSL と RGB の数値欄が出る。初期の未選択色は **RGB (10, 10, 255)**。選択色の初期値は **RGB (255, 0, 0)**。

基本色はクリックした時点でダイアログ内の色見本と RGB が更新される。数値欄は対象欄をクリックし、Home、Shift+End で数値を選んで数字を入力できた。OK で設定を反映して Part タブへ戻る。キャンセルでは開く前の色を保った。

![ColorStudy の初期状態。PChannel 11 と青いノート](figures/part-note-color-01-03b-study-open-0.jpg)

![Part タブ下部。Note Color の2ボタン](figures/part-note-color-02-04-initial-part-part-1.jpg)

![色の設定。基本色と作成した色](figures/part-note-color-03-05-unselected-base-2.jpg)

![展開後の HSL・RGB 欄。未選択は RGB 10、10、255](figures/part-note-color-04-06-unselected-base-expanded-2.jpg)

![初期状態で C5 をクリック。選択色は赤](figures/part-note-color-05-09-default-selected-0.jpg)

## 別表示とリンクを作る

1. Part ヘッダーから **Add Pattern Part(s)...**。**Add New Part Display** の PChannel を未使用の12から11へ下げると **Display Existing PartRef** が有効になる。
2. **Display Existing PartRef** を押す。PChannel 11 の別表示が追加され、ダイアログを開いたまま PChannel は12へ進む。
3. **Link To Existing Part... > Pattern: Pattern(11) > OK**。次に **Close**。PChannel 11 の2表示と12の表示に **L11／L12** が付く。3行でノートと位置がそろい、縦スクロールの下端付近まで移動した。画面上の PChannel 11 の上段を「第1表示」、その下を「第2表示」と記す。

原版保存に Part は1件、PartRef は2件。PChannel 11 の PartRef には表示設定が2件、PChannel 12 には1件ある。両 PartRef は同じ Part GUID を参照した。 [同梱ヘルプの Part タブ](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/partproperties.htm) · [同梱ヘルプのリンク](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/linkingparts.htm)

![Part ヘッダーの右クリックメニュー](figures/part-note-color-06-11-part-menu-1.jpg)

![未使用の PChannel 12。Display Existing PartRef は無効](figures/part-note-color-07-13-add-first-display-1.jpg)

![PChannel 11 に下げると既存の PartRef のボタンが有効](figures/part-note-color-08-14-existing-channel-11-1.jpg)

![同じ PChannel 11 の表示を追加。ダイアログは12に進む](figures/part-note-color-09-15-display-existing-0.jpg)

![PChannel 12 がリンクする既存 Part は Pattern(11)](figures/part-note-color-10-16-link-12-2.jpg)

![リンク後は下へスクロールし、画面に第2表示と L12](figures/part-note-color-11-18-close-add-0.jpg)

![3表示の状態を File から保存](figures/part-note-color-12-19-linked-baseline-file-menu-1.jpg)

## 同じ参照の2行で色を変えて選択する

第2表示のヘッダーから Part タブを開き、**Unselected...** を RGB **(28, 172, 64)** に設定。OK で Properties へ戻り、対象行のノートが緑になった。第1表示と L12 は既定の青。続いて第2表示の **Selected...** で基本色のマゼンタ **(255, 0, 255)** を確定した。

下へスクロールした画面の第2表示で E5 のノート (367, 306) をクリックすると、第2表示ではマゼンタ、L12 では赤。同じ選択を保って上へスクロールすると、第1表示でも同じ E5 が赤だった。第1表示で手前の C5 (354, 373) をクリックすると、少なくとも11の2表示では選択も同じ C5 に移った。各行は選択／未選択状態に応じ、その行に設定された色で描く。ノートのない位置をクリックすると色が未選択色に戻った。

![PChannel 11 の第2表示の Part タブ](figures/part-note-color-13-20-l11-second-part-1.jpg)

![第2表示の未選択色に RGB 28、172、64 を入力](figures/part-note-color-14-22g-blue-digits-2.jpg)

![第2表示は緑、同じ Part を参照する L12 は青](figures/part-note-color-15-24-l11-green-roll-0.jpg)

![第2表示の選択色の初期値は RGB 255、0、0](figures/part-note-color-16-27-second-selected-expanded-2.jpg)

![基本色で RGB 255、0、255 を選択](figures/part-note-color-17-28-magenta-basic-2.jpg)

![E5 を第2表示で選択。第2表示でマゼンタ、L12 で赤](figures/part-note-color-18-32-second-selected-bottom-0.jpg)

![上へスクロール。第1表示の E5 も赤、第2表示はマゼンタ](figures/part-note-color-19-34-second-selected-top-0.jpg)

![第1表示で C5 を選択。第2表示の選択も C5 に移動](figures/part-note-color-20-36-first-selected-top-0.jpg)

![ノートのない場所をクリック。第1と第2表示は青と緑](figures/part-note-color-21-37-clear-selection-top-0.jpg)

## PChannel 12 のリンク解除と独立後の変更

L12 の **Unselected...** をオレンジ **RGB (255, 128, 0)** に変えた。第2表示は緑のまま。L12 で E5 を選ぶと、第2表示の同じノートもマゼンタになった。L12 の未選択色を開き直し、白を選んで **キャンセル** すると、画面も保存値もオレンジを保った。

L12 ヘッダーの **Unlink Part Reference** を実行すると L11／L12 の L が外れた。`ppfd` は両方 **1 → 0**。この時点では Part GUID は1件で、両方の PartRef がその GUID を指した。12の **Selected...** をシアン **RGB (0, 255, 255)** に変えて E5 をクリックすると、12ではシアンになり、11の第2表示の同じ音にも選択が伝わってマゼンタになった。

12の第4小節の空白 (474, 547) を選び **Insert**。追加音は12だけに現れ、保存では12の Part GUID が分かれた。追加音はグリッド13、長さ191クロック。追加音を選んで **Delete** すると、両 Part はもとの6音に戻った。12は削除でも別の新しい GUID になり、11と独立したまま。以降、12で元からある E5 を選んでも、11の第2表示の E5 は緑で残った。

![PChannel 12 の Part タブ](figures/part-note-color-22-41-linked12-unselected-part-part-1.jpg)

![PChannel 12 の未選択色にオレンジを指定](figures/part-note-color-23-43-orange-2.jpg)

![L12 はオレンジ。L11 の第2表示は緑](figures/part-note-color-24-45-linked12-orange-0.jpg)

![L12 で E5 を選択すると、第2表示でも選択色](figures/part-note-color-25-47-selection-shared-with-l12-0.jpg)

![L12 の色の設定を開き直すとオレンジ](figures/part-note-color-26-51-l12-cancel-start-expanded-2.jpg)

![白を選んでキャンセルする直前](figures/part-note-color-27-52-l12-cancel-white-2.jpg)

![キャンセル後も L12 はオレンジ](figures/part-note-color-28-54-cancel-still-orange-0.jpg)

![L12 の Unlink Part Reference が有効](figures/part-note-color-29-56-unlink-menu-1.jpg)

![解除直後。L 表記が消え、色とノートは残る](figures/part-note-color-30-57-unlinked-roll-0.jpg)

![解除後、PChannel 12 の選択色にシアンを指定](figures/part-note-color-31-61-cyan-basic-2.jpg)

![12で E5 を選択。解除後も11の第2表示に選択が伝わる](figures/part-note-color-32-65-only-12-selected-0.jpg)

![第4小節への挿入で12にだけ新しい音が出る](figures/part-note-color-33-70-inserted-on-12-0.jpg)

![挿入音の削除後。12で E5 を選択しても11は緑](figures/part-note-color-34-75-independent-note-selection-0.jpg)

![最終保存。ノートは各6件、色は緑とオレンジ](figures/part-note-color-35-77-final-colors-saved-0.jpg)

## 再読込と対照

**ColorControl** を開くと初期の青／赤。作業側の対照ファイルは入力と全バイト一致した。同じ Producer で Project を閉じて開き直すと、ColorStudy の11の第1表示は青／赤、第2表示は緑／マゼンタ、12はオレンジ／シアン。12で E5 を選ぶと11は未選択色のまま。11の第2表示で E5 を選ぶと、第1表示にも選択が伝わった。

E5 を選択したまま11の第2表示を右端のボタン (615, 453) で折りたたむと、鍵盤と Variation ボタンが消え、細いノート概要には未選択の緑と選択中のマゼンタが出た。開き直すとピアノロールが戻った。再読込後に確認した作業ファイルは最後の保存版と一致。調査終了時は Project を閉じ、View の4項目、Tempo Modifier x50% で Producer 1プロセス。 [ピアノロールの画素測定](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/pixels.json)

![別 Segment の ColorControl は初期の青](figures/part-note-color-36-79-control-open-0.jpg)

![対照 Segment の選択色の初期値は赤](figures/part-note-color-37-82-control-selected-expanded-2.jpg)

![File から PatternExtra Project を閉じる](figures/part-note-color-38-85-close-before-readback-file-1.jpg)

![Project を開き直した後の ColorStudy](figures/part-note-color-39-88-study-reopen-open-0.jpg)

![再読込。第2表示と12の未選択色は緑とオレンジ](figures/part-note-color-40-90-reopened-bottom-0.jpg)

![再読込後、12の E5 がシアン、11は緑](figures/part-note-color-41-92-readback-12-selected-0.jpg)

![再読込後の PChannel 11 の第1・第2表示](figures/part-note-color-42-94-reopened-top-0.jpg)

![再読込後の PChannel 11 の選択色](figures/part-note-color-43-96-readback-11-selected-0.jpg)

![PChannel 11 の第2表示を折りたたむ。緑とマゼンタの細線](figures/part-note-color-44-98-collapsed-color-summary-0.jpg)

![第2表示を開き直す。鍵盤とピアノロールが戻る](figures/part-note-color-45-100-green-display-restored-0.jpg)

色は未選択／選択の順で示す。

| 原版保存 | L 表記 | Part の実体 | 11の第1表示 | 11の第2表示 | 12 |
| --- | --- | --- | --- | --- | --- |
| [3行を表示](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/19-linked-baseline.sgp) | あり | 1 | #0A0AFF／#FF0000 | #0A0AFF／#FF0000 | #0A0AFF／#FF0000 |
| [第2表示の未選択色を変更](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/25-green-secondary-display.sgp) | あり | 1 | #0A0AFF／#FF0000 | #1CAC40／#FF0000 | #0A0AFF／#FF0000 |
| [第2表示の選択色を変更](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/38-selected-secondary-display.sgp) | あり | 1 | #0A0AFF／#FF0000 | #1CAC40／#FF00FF | #0A0AFF／#FF0000 |
| [L12 の未選択色を変更](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/49-linked-colors.sgp) | あり | 1 | #0A0AFF／#FF0000 | #1CAC40／#FF00FF | #FF8000／#FF0000 |
| [白を選びキャンセル](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/55-after-cancel.sgp) | あり | 1 | #0A0AFF／#FF0000 | #1CAC40／#FF00FF | #FF8000／#FF0000 |
| [リンク解除直後](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/58-unlinked-colors.sgp) | なし | 1 | #0A0AFF／#FF0000 | #1CAC40／#FF00FF | #FF8000／#FF0000 |
| [解除後に12の選択色を変更](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/67-independent-colors.sgp) | なし | 1 | #0A0AFF／#FF0000 | #1CAC40／#FF00FF | #FF8000／#00FFFF |
| [12に1音を挿入](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/71-after-note-edit.sgp) | なし | 2 | #0A0AFF／#FF0000 | #1CAC40／#FF00FF | #FF8000／#00FFFF |
| [挿入音を削除](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/saved/77-final-colors.sgp) | なし | 2 | #0A0AFF／#FF0000 | #1CAC40／#FF00FF | #FF8000／#00FFFF |

掲載画面 48 枚、原版保存 9 点。色は表示設定チャンク **pprc** のオフセット **4（未選択）／8（選択）** に Windows の **COLORREF**（32ビットの 0x00BBGGRR）で入る。保存順は画面の上下順と異なる場合があった。PChannel 11 の2件は色と照合し、一時挿入の保存を除くと、両方の参照先のノート6件は入力と一致した。 [出力の照合](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/audit.json) · [元画像と寸法](../../../work/original-gui/SEG-14-pattern-note-color/20261115T111910828033Z/published-figures.json)

![表示切替後の保存確認。No All で最後の保存版を保持](figures/part-note-color-46-104-final-close-project-1.jpg)

![調査終了時の View。必要な4項目にチェック](figures/part-note-color-47-106-final-view-1.jpg)

![Project を閉じた Producer。Tempo Modifier は x50%](figures/part-note-color-48-108-final-idle-0.jpg)
