# UIF-06-02 HeartlandのPattern・Motif一覧とProject Tree

## 原版と入力

O。UI04の図03・04を個別に目視した。DirectMusic Producer 5.3.0.900の2026-10-03撮影で、各2852×1460 px。Style子窓を最大化し、4/4、112.00 BPM、DefaultのBandとチェックが見える。上段はA・A1・A2・A3・B・B1・C・C1・C2・D・D1・D2に続き、break・end・fill・introの順。A3のGroove Rangeは26〜50、endは2小節。Dest Rangeはいずれも1〜100。EmbellishmentはI・F・B・Eの位置を使い分け、Chord Rhythmは拍ごとの長短で表示される。下段はaccordion・fiddle・guitar・organ。図03ではツリーのMotifsが閉じ、図04では展開して紫の音符アイコン付きの4件が見える。両図ともツリーの選択はHeartlandで、一覧の行には選択色がない。[図03 一覧](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-03-heartland.jpg) · [図04 ツリー展開](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-04-motifs-expanded.jpg) · [原版の記録](../../legacy/windows/docs/analysis/original-gui/ui-04-style-motif.md#pattern-と-motif-がある-style)

D。UIF-05-34で取得済みの `DMP9.zip` にある `data1.cab` から、`QuickStart Files` の5ファイルだけを展開した。サイズとSHA-256は旧取得台帳の全5件と一致。`Heartlnd.stp` は108,480 bytesで、旧Windowsの観測記録にも同一のSHA-256がある。合成素材を介さず、原版配布物の作業コピーをMacで開いた。図03・04の撮影時のファイルの絶対パスは旧資料で未確定。原版のHelpは上段のPattern・下段のMotifと、スタイルをダブルクリックする入口を説明している。[配布物の取得記録](ui-fidelity-uif-05-34-2026-11-14.md) · [取得台帳](../../legacy/windows/docs/acquisition-manifest.json) · [WindowsのStyle観測](../../legacy/windows/docs/analysis/style-contract.md) · [展開ログ](../../local/evidence/ui-fidelity/UIF-06-02/quickstart-extraction.log) · [原版Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/styledesignerwindow.htm)

## macOS Release版の差と修正

L。macOS 15.6.1、Retina 2×の1280×828 pt・900×828 ptで、原版と対応するツールバー9段を表示し、`QuickStart.pro` からHeartlnd.stpを開いて最大化した。修正前はSTPに格納された順で `break` がB1とCの間にあり、既存Styleを開いた直後はHeartlandの枝が閉じていた。Embellishmentの文字は同じx位置にあり、上段は末尾近くまで行が詰まりスクロールバーが出ていた。[修正前の画面](../../local/evidence/ui-fidelity/UIF-06-02/baseline-all-toolbar.jpg)

L・I。表は通常のPatternを先に、Embellishment付きのPatternを後ろに表示し、各群の中ではSTP内の順を使う。表の各行は元のPatternを参照する。既存Styleをツリーから初めて開いたときにBands・Motifs・Patternsを表示し、Motifに紫の音符アイコンを付けた。表の見出しと値の座標を個別に合わせ、Groove／Destの両端とI・F・B・Eを所定の位置に描いた。行送りを14 ptにし、拍印の間隔と段の境界を調整した。選択したMotif名が長い場合はツリーを横に移動して表示する。[1280 ptの初期画面](../../local/evidence/ui-fidelity/UIF-06-02/wide-final-initial.jpg) · [1280 ptの展開](../../local/evidence/ui-fidelity/UIF-06-02/wide-final-expanded.jpg) · [900 ptの初期画面](../../local/evidence/ui-fidelity/UIF-06-02/narrow-initial.jpg) · [Styleの表](../../apps/desktop/src/editors/StyleEditor.cpp) · [Project Tree](../../apps/desktop/src/Main.cpp)

L。画像上の最初のPattern行の上端とMotif側の境界線は、原版738／1216 px。Macの修正前は738／1226 px、修正後は両幅とも738／1216 px。Chord Rhythmは原版とMacの各16行を画像から読み取り、STPに記録された各小節の拍と照合した。たとえばAは第1拍、A1は第1・第3拍、endは2小節とも全拍に長い線がある。両画像の拍間隔は6 px。線の高さは原版で長16／短4 px、Macで長12／短6 pxで、字形や線の高さには差が残る。[独立検証の結果](../../local/evidence/ui-fidelity/UIF-06-02/verification.json) · [検証手順](../../local/evidence/ui-fidelity/UIF-06-02/verify.py)

## 選択とファイルの照合

L。1280 ptはクリック、900 ptは右矢印でMotifsを展開した。ツリーのorganを選ぶと下段のorganに選択が移り、下段のaccordionを選ぶとツリーのaccordionも選ばれた。900 ptでは表のbreakをReturnで開き、`Pattern: Heartland - break` に到達することを確認。その後、ツリー幅156 ptで表からaccordionを選ぶと横位置が37 ptになり、Patternsを展開したままでも名前の末尾まで見えた。ツリーのC1を選ぶと上段のC1が選択された。別々のReleaseプロセスを終了し、入力コピーの5ファイルが配布データと全バイト一致することを確認した。Release CTestは145件成功した。[ツリーからorganを選択](../../local/evidence/ui-fidelity/UIF-06-02/narrow-tree-organ.jpg) · [一覧からaccordionを選択](../../local/evidence/ui-fidelity/UIF-06-02/narrow-list-accordion.jpg) · [ツリー幅156 pt](../../local/evidence/ui-fidelity/UIF-06-02/narrow-tree-tight.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-06-02/accessibility.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-02/ctest-release.log)

UIF-06-02を修正して受入。UI04の掲載画像は累計4/9。グループ内の別の並び方と、原版で表とツリーを選択したときの色・フォーカスは未観測。配布ProjectではMacのツリーにDemoMIDI.midと欠落中のvssver.sccがUnavailableとして表示され、兄弟項目の順・Transport表示にも図03との差がある。次はUIF-06-03でBandのない3/8のStyleを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の作業](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
