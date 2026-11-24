# Style DesignerのPattern表・Motif一覧とProject Tree

2026-11-12（日本時間）。GUI-05Dのうち、Style Designerの新規作成・一覧・選択と保存をmacOS arm64のReleaseで照合した。原版の根拠はコミット `e48dba8` に収録された DirectMusic Producer 5.3.0.900 の撮影（O）。新規Style、Heartland、Bandを持たない3/8の読込例を使った。[UI04の撮影と来歴](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md)

## 新規作成と既存文書

ReleaseのNew FilesでStyleを選び、`Style1` と入力した。TreeはBands／Motifs／Patternsの順。Style Designerは4/4、120.00 BPM、DefaultがオンのBand1、1小節のPattern1を表示した。上段のPattern1はGroove Range・Dest Rangeともに1〜100、下段のMotif一覧は空だった。保存したRIFFの拍子・テンポ・両範囲・1拍目のChord Rhythm・Band1のGUIDと、Projectのファイル参照を独立に読み戻した。[原版の新規Style](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-02-new-style.jpg) · [保存値の照合結果](../../local/evidence/gui05d-style-designer/verified.json)

既存読込には、137 BPM・3/8・`NativePattern` 1件を持つ合成文書を使った。短い10バイトのPatternヘッダーを開け、Bandsは空で選択不可、Defaultはオフだった。Projectの保存後もSTPは入力とバイト単位で一致した。Dest RangeはPatternヘッダーに値がある場合に表示し、Chord Rhythmは小節ごとのビットから描いた。[原版の読込例](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-09-style-opened.jpg) · [DirectX SDKのStyle Form](https://documentation.help/DirectMusic/styleform.htm)

## 選択、編集と別起動

`Heartland Study.stp` は撮影の名称・行構成を使った合成文書。112 BPM、Pattern 16件、Motif 4件、Style所有のBand 2件を持つ。Macの1280×800 ptの表示で、上段の7列、Grooveの4範囲、EmbellishmentのB／E／F／I、Chord Rhythmの縦線と下段4件を確認した。Treeでorganを選ぶと下段でも選択され、一覧からaccordionやAを選ぶとTreeの対応する行が展開・選択された。拍子ボタンから詳細設定を開き、下端に編集ボタンを置く構成をMac側で採用した。[原版のHeartland](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-03-heartland.jpg) · [Mac Releaseの別起動画面](../../local/evidence/gui05d-style-designer/02-restored.png) · [合成入力の生成手順](../../local/evidence/gui05d-style-designer/fixture.cpp)

BandsでAlternateを選び、Defaultをオンにした。UndoでDefault、RedoでAlternateが先頭になり、保存後の別起動でもAlternateが選択済みだった。Macでは既存の試聴が先頭の所有Bandを選ぶ規則を使い、Defaultの変更時にSTPのBandスロットを並べ替える。保存ファイルを独立に比較し、2つのBandの並び以外のchunk、Bandの内容・GUIDが一致した。別起動後にTempoを112.00から115.50へ変更し、表へフォーカスを戻して文書のUndoで112.00を復元した。再保存後のProjectと3つのStyleは、別起動前のSHA-256に一致した。[保存値の照合手順](../../local/evidence/gui05d-style-designer/verify.py) · [別起動前のSHA-256](../../local/evidence/gui05d-style-designer/saved.sha256)

一覧からaccordionを開き、単独でPlay Motifを実行した。48 kHzのCore Audio callbackで非ゼロ13,575 framesと同時発音1音を確認した。音響録音・聴取と、3タブで設定したMotifをPrimaryに重ねて個別停止する試験は後続の受入に残る。Debug／ReleaseのCTest各137件、core ASan／UBSanの136件が成功した。[Core Audio計測](../../local/evidence/gui05d-style-designer/live.json) · [GUI-05D・Eの残る受入](../plans/original-gui-fidelity-plan.md#styleと和声の受入手順)
