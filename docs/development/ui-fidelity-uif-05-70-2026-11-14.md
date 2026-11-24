# UIF-05-70 Waveレイヤーの挿入と縦スクロール

## 原版の観測

O。SEG-14の4枚を個別に目視した。Variation列の左端のバーで全表示に戻すと、aにSfxCow、bにSfxSheepが見える。bの見出しを右クリックすると、Insert Layerが有効、Delete Layer(s)が灰色の2項目のメニューが開く。Insert Layerの直後はaとその下の無名行が見える。縦スクロールの下矢印を1回押すと上段が無名行、下段がcになり、SfxSheepが見える。再起動の本文にあるaからの表示と、下矢印でcを表示した再起動後の画像も照合した。[全表示](../../legacy/windows/docs/analysis/original-gui/figures/wave-58-all-active-both-items.jpg) · [レイヤーメニュー](../../legacy/windows/docs/analysis/original-gui/figures/wave-59-layer-b-menu.jpg) · [挿入直後](../../legacy/windows/docs/analysis/original-gui/figures/wave-60-insert-layer.jpg) · [下矢印1回後](../../legacy/windows/docs/analysis/original-gui/figures/wave-61-scroll-to-layer-c.jpg) · [再起動後に下矢印を押した画面](../../legacy/windows/docs/analysis/original-gui/figures/wave-85-reopen-sheep-visible.jpg) · [保存と再起動の本文](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#保存と-producer-の再起動)

D。配布版DLLは、レイヤーを参照するWave項目があるかを調べ、見出しの文字色を切り替える。レイヤーの右クリックは専用のメニューを読み込む。同梱HelpではInsert Layerを押下した行の上に作る手順を説明している。今回は空行の見出しが無名になる実機の表示を採用した。[DLLの該当箇所とSHA-256](../../local/evidence/ui-fidelity/UIF-05-70/reference-layer-menu.txt) · [Parts and LayersのHelp](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/partsandlayersinthewavetrack.htm)

## macOS Release版の変更と照合

L。変更前も挿入と下矢印は機能したが、右クリックで波形編集用のメニューが開き、挿入した空行にはbと表示されていた。Music Timeのレイヤーに押せる見出しを設け、右クリックに原版と同じ2項目を表示するようにした。見出しの文字はWave項目がある行に表示する。スクロール時は波形と見出しを同じ行数だけ動かす。Music Timeのレイヤー表示は保存したSegmentを開くと先頭に戻し、Variation表示は復元する。[変更前のメニュー](../../local/evidence/ui-fidelity/UIF-05-70/before-menu.jpg) · [変更前の挿入直後](../../local/evidence/ui-fidelity/UIF-05-70/before-inserted.jpg) · [変更後のメニュー](../../local/evidence/ui-fidelity/UIF-05-70/wide-menu.jpg) · [Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp)

L。1280／900 ptで、Variation 1の単独表示から全32表示に戻し、aとbの2波形を確認した。bの見出しのInsert Layerでaと無名行が見え、下矢印1回で無名行とcに切り替わった。1280 ptでは上矢印、Undo／Redoを確認した。cを表示したまま保存した900 ptのコピーを別プロセスで開くと、aと無名行を表示した。両項目の見出しで選択し、F11でSfxCowのStart `3:1:1:0` とVariation 2〜32、SfxSheepのStart `4:4:2:0` とVariation 1を確認した。[全Variationを表示](../../local/evidence/ui-fidelity/UIF-05-70/wide-all.jpg) · [空行の挿入](../../local/evidence/ui-fidelity/UIF-05-70/wide-inserted.jpg) · [900 ptで下矢印を1回](../../local/evidence/ui-fidelity/UIF-05-70/narrow-down.jpg) · [再起動直後](../../local/evidence/ui-fidelity/UIF-05-70/reopen-top.jpg) · [SfxCowの所属](../../local/evidence/ui-fidelity/UIF-05-70/reopen-cow-variations.jpg) · [SfxSheepの時刻](../../local/evidence/ui-fidelity/UIF-05-70/reopen-sheep-wave.jpg)

L。両幅の出力SGPは全バイト一致。入力との差はSfxSheepの `wvcu` のレイヤー番号1→2と、Partの `qWLd` の行数2→3の2箇所だった。Waveの物理・論理時刻、長さ、所属、参照と20の依存文書は一致した。Release CTestは145件成功。再生は直前のケースで確認済みで、今回の照合は画面・履歴・保存値を対象とした。[独立検査](../../local/evidence/ui-fidelity/UIF-05-70/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-70/ctest-release.log)

全表示、専用メニュー、無名行の挿入、下矢印、保存と再読込を受入。原版画像と同じくDelete Layer(s)は灰色で表示し、このコマンドの有効条件と削除操作は保留する。次は未使用のPChannelへWave Partを追加する。
