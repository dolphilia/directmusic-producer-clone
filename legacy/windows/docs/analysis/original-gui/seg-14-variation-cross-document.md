# SEG-14　Variation Choices の別 Segment への貼り付けと IMA

[調査計画](README.md) · [同一表の行操作](seg-14-variation-choices-rows.md) · [コード条件](seg-14-variation-chord-criteria.md) · [試験素材](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/fixture.json) · [32行の保存値](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/versions.json)

2026-11-15、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 の調査用コピー。専用 Project に調査用 Segment を6点置いた。既存の保存素材を複製し、文書名、Segment GUID、Part GUID とその参照を分けた。各場面の全景は1280×752 px。青い光と黒い矢印は操作ツールの表示。View の **Project Tree・Standard Toolbar・Status Bar・Transport Controls** を表示した。 [素材の生成手順](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/prepare_paste.py)

| Segment | 用途 | 初期の行1〜5 |
| --- | --- | --- |
| [DmSource](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/inputs/PatternExtra/DmSource.sgp) | DirectMusic 行1・2、無効な行5のコピー元 | DM・DM・DM・DM・無効 |
| [DmTarget](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/inputs/PatternExtra/DmTarget.sgp) | 行数の警告、行4・5への貼り付け、行2の無効化 | DM・DM・DM・DM・無効 |
| [ImaSource](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/inputs/PatternExtra/ImaSource.sgp) | 行2が IMA、行3が DirectMusic のコピー元 | IMA・IMA・DM・無効・無効 |
| [MixedTarget](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/inputs/PatternExtra/MixedTarget.sgp) | 上記2行の貼り付け先。開始時の行1〜4は DirectMusic | DM・DM・DM・DM・無効 |
| [ImaTarget](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/inputs/PatternExtra/ImaTarget.sgp) | DirectMusic 行を行1へ貼り付け。開始時の行1・2は IMA | IMA・IMA・DM・無効・無効 |
| [ConvertRows](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/inputs/PatternExtra/ConvertRows.sgp) | メニューの IMA・DirectMusic と混在行の一括指定 | IMA・IMA・DM・無効・無効 |

## 2行のコピーと別 Segment の行数警告

1. Project Tree から **DmSource** の Segment を開き、Pattern Part の音符と疑問符（567, 219）から **Variation Choices** を開く。
2. 番号の右にある細い行ボタンで行1→2をドラッグする。行1と2のボタンと条件セルが赤くなる。行1を右クリックし、**Copy Row(s)**。コピー前の **Paste Row(s)** は灰色。
3. コピー元の表を開いたまま Project Tree から **DmTarget** を開き、その Variation Choices に移る。行4だけを選び **Paste Row(s)** を押す。メニュー項目は黒く、実行すると **Style Designer** がコピーした行数と選択行数をそろえるよう求める。**OK** の後も行4選択が残る。再保存した条件32行と無効ビットは初期値と一致した。
4. いったん行3へ選択を移す。行4→5をドラッグして赤い4・5をそろえ、**Paste Row(s)** を押す。赤い行選択が消え、4は **Functions の I を外した値**、5は **Root の b を外した値**になった。5は網掛けが消えて有効に変わる。**Edit** を開いた時点の **Undo** と **Redo** は灰色。**File > Save DmTarget.sgp** で保存する。

上端の行ボタンは x=218、y=130、行の間隔は18 px。掲載したメニューの座標はメニュー自身の左上が原点。**Copy Row(s)** は (65, 68)、**Paste Row(s)** は (65, 89)。親と子を最大化し、書き出し用ツールバーを外した撮影時の位置。

![DmSource の初期値。行1は I、行2は b が薄い](figures/var-paste-01-04-source-table-0.jpg)

![コピー元を行1から2にドラッグ。両行が赤い](figures/var-paste-02-05-source-pair-0.jpg)

![コピー前の行メニュー。Paste Row(s) は灰色](figures/var-paste-03-06-source-copy-menu-1.jpg)

![貼り付け前の DmTarget。行5は網掛け](figures/var-paste-04-09-target-table-0.jpg)

![別の表で1行だけの選択でも Paste Row(s) は黒い](figures/var-paste-05-11-size-mismatch-menu-1.jpg)

![コピー元と選択行の数をそろえる警告](figures/var-paste-06-11-size-mismatch-paste-1.jpg)

![警告を閉じた後は行4の選択が残る](figures/var-paste-07-12-warning-ok-0.jpg)

![貼り付け先の行4・5を選択](figures/var-paste-08-15-target-pair-0.jpg)

![行4は I、行5は b が薄い。行5の網掛けが消えた](figures/var-paste-09-17-dm-pasted-0.jpg)

![貼り付け直後の Edit。Undo と Redo は灰色](figures/var-paste-10-18-dm-edit-menu-1.jpg)

![File > Save DmTarget.sgp](figures/var-paste-11-20-dm-paste-pair-file-menu-1.jpg)

## コピー元を閉じた後の無効行

**Window** には2つの Variation Choices と2つの Segment が別々に出る。この時点の一覧は DmTarget の表、DmTarget の Segment、DmSource の表、DmSource の Segment の順。**DmSource の表**を選んだ直後、タイトルは DmSource、Transport の対象欄は DmTarget のままだった。表の行5を選んで **Copy Row(s)**。×でコピー元の表を閉じ、**Window > Segment: DmSource** を選んでコピー元の Segment も閉じる。その後も DmTarget の行2で **Paste Row(s)** は有効だった。

貼り付けると DmTarget の行2は網掛けになり、保存値は 0x20000000、無効ビットの全体値は **0xFFFFFFE0 → 0xFFFFFFE2**。行5は有効のまま。Segment の Part で番号5をダブルクリックするとピアノロールは空になり、4をダブルクリックすると4に属する3音が描かれた。行の貼り付けで保存されたノートの時刻・音高・所属ビットは照合した全状態で一致した。

![Window に2つの表と2つの Segment](figures/var-paste-12-21-window-menu-two-tables-1.jpg)

![タイトルは DmSource の表、Transport は DmTarget](figures/var-paste-13-22-back-source-table-0.jpg)

![DmSource の無効な行5だけを選択](figures/var-paste-14-23-source-disabled-only-0.jpg)

![無効な行の Copy Row(s) も有効](figures/var-paste-15-24-copy-disabled-menu-1.jpg)

![表を閉じた後、Window でコピー元の Segment を選ぶ](figures/var-paste-16-27-source-segment-menu-1.jpg)

![コピー元の Segment を閉じる](figures/var-paste-17-28-close-source-segment-0.jpg)

![コピー元を閉じた後も DmTarget の Paste Row(s) は有効](figures/var-paste-18-31-paste-after-close-menu-1.jpg)

![行2が網掛け。行4・5の貼り付け結果も残る](figures/var-paste-19-32-target-disabled-0.jpg)

![Part の番号5をダブルクリック。ピアノロールは空](figures/var-paste-20-35-dm-target-only-five-0.jpg)

![Part の番号4をダブルクリック。3音が表示される](figures/var-paste-21-36-dm-target-only-four-0.jpg)

## IMA と DirectMusic を含む2行の貼り付け

両形式で表の全体幅と行高は共通。**IMA** の Functions は I〜VII の7列、Root は **b/#・M・m・oth**、Type は **Sim・Com**、Dest は **→ I・→ V**。**DirectMusic** の Functions は1度につき3種で計21列、Root は **S・b・#**、Type は **tri・6.7・Com**、Dest は **→ I・→ V・→ Oth**。列の構成は行ごとに変わる。IMA だけを選んだメニューでは **IMA** にチェック。今回の混在選択では、2つの形式項目は両方表示され、チェックは見えなかった。 [原版ヘルプの行メニュー](../../../../../work/analysis/original-manual-session/20261010T031624075Z/help-extracted/htm/variationchoiceswindow.htm)

**ImaSource** の行2（IMA、0x57FFFFFF）と行3（DirectMusic、0x67FFFFFF）をいっしょにコピーし、**MixedTarget** の行1・2に貼り付けた。行1は IMA の列構成に変わり、行2は DirectMusic のまま Dest の **→ Oth** だけが黒字になった。保存した行1・2の条件は、コピー元の行2・3とそれぞれ全ビット一致した。

逆方向は **DmSource** の行2（DirectMusic、Root の b がオフ）を **ImaTarget** の IMA 行1へ貼り付けた。貼り付けた行1は DirectMusic の列構成になり、Root の b が薄い。行2は従来の IMA のまま。保存で行1は **0x4FFFFFFF → 0x7FBFFFFF**、行2・3の値は一致した。いずれも赤い選択が貼り付け後に消えた。

![ImaSource は行1・2が IMA、行3が DirectMusic](figures/var-paste-22-38-ima-source-table-0.jpg)

![IMA の1行を選んだ行メニュー](figures/var-paste-23-40-ima-row-menu-1.jpg)

![IMA の行2と DirectMusic の行3を選択](figures/var-paste-24-43-select-ima-and-dm-0.jpg)

![混在選択の行メニュー](figures/var-paste-25-44-copy-ima-and-dm-menu-1.jpg)

![MixedTarget の貼り付け前。上4行は DirectMusic](figures/var-paste-26-46-mixed-target-table-0.jpg)

![行1・2を選択](figures/var-paste-27-47-mixed-target-pair-0.jpg)

![行1が IMA に切り替わり、行2は DirectMusic](figures/var-paste-28-49-mixed-pasted-0.jpg)

![DirectMusic のコピー元は b を外した行2](figures/var-paste-29-53-dm-source-row2-0.jpg)

![ImaTarget の貼り付け前。上2行は IMA](figures/var-paste-30-56-ima-target-table-0.jpg)

![IMA の行1を選択](figures/var-paste-31-57-ima-target-row1-0.jpg)

![行1が DirectMusic に変わり、b が薄い。行2は IMA](figures/var-paste-32-59-dm-into-ima-result-0.jpg)

## 右クリックメニューで形式を切り替える

**ConvertRows** の行1だけを選び、右クリックメニューの **DirectMusic**（65, 142）を選んだ。行1は **0x4FFFFFFF → 0x7FFFFFFF**。同じ行で **IMA**（65, 119）を選んで戻すと **0x5FFFFFFF**。選び直した形式の全条件が黒字になり、開始時の保存値とは異なった。

行3は初め DirectMusic で Dest の **→ Oth** のみを選んだ **0x67FFFFFF**。**IMA** を選ぶと **0x5FFFFFFF** になって Dest は2列。**DirectMusic** へ戻した時点では **0x7FFFFFFF** になり、3つの Dest はすべて黒字だった。この往復の間、行の有効状態を維持した。

混在する2行にも **DirectMusic** を指定した。先に行3の Root の **b**（708, 166）を外し、行2（IMA）と行3（DirectMusic）をドラッグで選択。行2は全条件がオンの DirectMusic（0x7FFFFFFF）になり、行3は b を外した **0x7FBFFFFF** を保持した。ここでは指定した形式に切り替わった行に既定条件が入った。選択した行がすべて白または網掛けに戻るところまで撮影した。

![ConvertRows の初期状態。行3の Dest は → Oth のみ](figures/var-paste-33-62-conversion-table-0.jpg)

![IMA の行1で DirectMusic を選ぶ](figures/var-paste-34-64-convert-ima-to-dm-menu-1.jpg)

![行1の全条件が黒字の DirectMusic に変わる](figures/var-paste-35-65-row1-now-dm-0.jpg)

![行1を IMA に戻した時点](figures/var-paste-36-69-row1-after-roundtrip-0.jpg)

![DirectMusic の行3のメニューで IMA を選ぶ](figures/var-paste-37-72-row3-to-ima-menu-1.jpg)

![行3も IMA。Dest は2列](figures/var-paste-38-73-row3-now-ima-0.jpg)

![行3を DirectMusic に戻すと Dest は3条件とも黒字](figures/var-paste-39-77-row3-after-roundtrip-0.jpg)

![一括指定の前。行2は IMA、行3は b を外した DirectMusic](figures/var-paste-40-80-mixed-format-custom-0.jpg)

![異なる形式の行2・3を同時に選択](figures/var-paste-41-82-select-mixed-format-0.jpg)

![選択中の2行に DirectMusic を指定](figures/var-paste-42-83-mixed-to-dm-menu-1.jpg)

![行2が DirectMusic へ変わり、行3は b が薄いまま](figures/var-paste-43-84-mixed-format-result-0.jpg)

## 保存値と再読込

| Segment | 保存時点 | 行1 | 行2 | 行3 | 行4 | 行5 | 無効ビット |
| --- | --- | --- | --- | --- | --- | --- | --- |
| DmTarget | [行数警告を閉じた後](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/13-dm-count-warning.sgp) | 7FE00001 | 7FE00010 | 7FE00080 | 7FE00008 | 20000000 | FFFFFFF0 |
| DmTarget | [別 Segment から行4・5へ貼り付け](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/20-dm-paste-pair.sgp) | 7FE00001 | 7FE00010 | 7FE00080 | 7FFFFFFE | 7FBFFFFF | FFFFFFE0 |
| DmTarget | [コピー元を閉じてから無効行を行2へ](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/33-dm-disabled-after-close.sgp) | 7FE00001 | 20000000 | 7FE00080 | 7FFFFFFE | 7FBFFFFF | FFFFFFE2 |
| MixedTarget | [IMA・DirectMusic の2行を行1・2へ](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/50-ima-dm-pair-into-dm.sgp) | 57FFFFFF | 67FFFFFF | 7FE00080 | 7FE00008 | 20000000 | FFFFFFF0 |
| ImaTarget | [IMA の行1へ DirectMusic 行を貼り付け](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/60-dm-single-into-ima.sgp) | 7FBFFFFF | 57FFFFFF | 67FFFFFF | 20000000 | 20000000 | FFFFFFF8 |
| ConvertRows | [行1を IMA から DirectMusic へ](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/66-row1-ima-to-dm.sgp) | 7FFFFFFF | 57FFFFFF | 67FFFFFF | 20000000 | 20000000 | FFFFFFF8 |
| ConvertRows | [行1を IMA へ戻す](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/70-row1-roundtrip.sgp) | 5FFFFFFF | 57FFFFFF | 67FFFFFF | 20000000 | 20000000 | FFFFFFF8 |
| ConvertRows | [行3を DirectMusic から IMA へ](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/74-row3-dm-to-ima.sgp) | 5FFFFFFF | 57FFFFFF | 5FFFFFFF | 20000000 | 20000000 | FFFFFFF8 |
| ConvertRows | [行3を DirectMusic へ戻す](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/78-row3-roundtrip.sgp) | 5FFFFFFF | 57FFFFFF | 7FFFFFFF | 20000000 | 20000000 | FFFFFFF8 |
| ConvertRows | [行3の Root の b をオフ](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/81-mixed-format-input.sgp) | 5FFFFFFF | 57FFFFFF | 7FBFFFFF | 20000000 | 20000000 | FFFFFFF8 |
| ConvertRows | [混在する行2・3に DirectMusic を指定](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/saved/85-mixed-format-command.sgp) | 5FFFFFFF | 7FFFFFFF | 7FBFFFFF | 20000000 | 20000000 | FFFFFFF8 |

**File > Close Project PatternExtra** で閉じた。保存確認では **No All** を押し、表を見直したあとの未保存状態を破棄した。同じ Producer プロセスで Project と4つの編集済み Segment の表を再度開いた。DmTarget の無効な行2と、新たに有効になった行5、MixedTarget と ImaTarget の混在形式、ConvertRows の行3の b オフを確認。各作業ファイルは最後に採取した保存版と全バイト一致した。

文書 GUID を維持し、行を編集した保存10点では Part GUID が変わった。各 PartRef は各保存の Part GUID と一致した。4文書の Note レコードは所属を含めて一致。原版の保存で、Segment ヘッダー末尾にゼロが追加され、コード名の終端後の値や、2コード素材のコード設計チャンクの個数が変わった。コードの開始時刻・ルート・構成音と表示名は一致した。今回の再読込は同じプロセスでの確認。

![Project を閉じる前の保存確認](figures/var-paste-44-87-close-for-readback-close-project-1.jpg)

![再読込後の DmTarget。行2は網掛け、4と5はそれぞれ別の条件](figures/var-paste-45-89-readback-dm-table-0.jpg)

![再読込後の MixedTarget。行1が IMA、行2が DirectMusic](figures/var-paste-46-90-readback-mixed-table-0.jpg)

![再読込後の ImaTarget。行1が DirectMusic、行2が IMA](figures/var-paste-47-91-readback-ima-table-0.jpg)

![再読込後の ConvertRows。行1が IMA、行2・3が DirectMusic](figures/var-paste-48-92-readback-convert-table-0.jpg)

掲載画面 50 枚、保存 SGP 11 点。出所、操作後の元画像、保存値、Project を開き直した画面を照合した。ノート等のイベントの比較は保存データを使用した。Producer は1プロセスで応答中。Project を閉じ、View は調査用の4項目に戻した。 [画像の対応表](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/published-figures.json) · [行選択の集計](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/selection.json) · [照合](../../../work/original-gui/SEG-14-variation-cross-document/20261115T095453018Z/audit.json)

![終了時の View。表示は4項目](figures/var-paste-49-96-final-view-1.jpg)

![Project を閉じた Producer](figures/var-paste-50-98-final-idle-0.jpg)
