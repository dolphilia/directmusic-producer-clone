# UIF-03-18 PBendを開いた状態でExpressionを追加

## 原版の根拠と受入条件

- O。PBendを開いた状態の種別一覧は245×206 pxで17行。先頭で青く選ばれた `PBend` に `- create` がなく、17行目は `11 Expression Controller - create`。確定後は選択中の赤いPBendと淡黄色の背景が残り、その下に灰色の空のExpressionが開く。左欄には `CC: 11 Express` まで見え、右端には両レーンにマイナスがある。[原版の種別一覧](../../legacy/windows/docs/analysis/original-gui/figures/cc-34-expression-in-list.jpg) · [原版の追加直後](../../legacy/windows/docs/analysis/original-gui/figures/cc-36-expression-lane.jpg)
- O。後続の曲線付きの画面ではExpressionのマイナスで両行を畳み、`PB, Expr` をダブルクリックすると2行とも開いた。別起動で第1 Partを展開した際も両レーンと曲線が復元された。[原版の要約](../../legacy/windows/docs/analysis/original-gui/figures/cc-42-expression-minus.jpg) · [原版の再展開](../../legacy/windows/docs/analysis/original-gui/figures/cc-43-double-click-summary.jpg) · [原版の保存と別起動](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#取消保存別プロセスでの確認)
- L。変更前のMac版でも種別一覧の17行は同じ順序と表記だった。追加直後は赤いPBendの選択が残る一方、淡黄色の背景が新規Expressionに移った。ラベルは `CC: 11 Expre…`、ExpressionのマイナスはPBendのものより4 pt右にあった。[変更前の一覧](../../local/evidence/ui-fidelity/UIF-03-18/before-list.jpg) · [変更前の追加直後](../../local/evidence/ui-fidelity/UIF-03-18/before-added.jpg)

1. 1280 ptと900 ptで種別一覧の表記と順序を照合する。Cancelで元のPBendが残り、OKで選択中のPBendの下に空のExpressionが追加されることを確認する。
2. ラベル、選択色とレーンの順序、Expression側のマイナス、要約からの展開を照合する。
3. 保存・Undo／Redo・別起動で、空のExpressionのレーン宣言と開閉状態、既存PBendの値を照合する。既存の演奏イベントは書き出したSMFで比較する。

## 実装とReleaseでの照合

展開済みのCC行に別のレーンを追加するとき、操作元のコントローラーを選択したままにした。左欄にも選択中の淡黄色を使い、レーン名は欄の端で省略記号なしに切る。追加行のマイナスはPBendと同じ17×16 ptの描画で右端からの位置を揃え、その枠をクリック判定に用いた。[Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp) · [レーン比較（上から原版、変更前、変更後）](../../local/evidence/ui-fidelity/UIF-03-18/lanes-comparison.png)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、ツールバー2段、停止中、4/4・120 BPM・150 pt／小節。UIF-03-17で保存した3 PartのSGPを使用した。PBendの曲線上から追加ダイアログを開き、244×206 ptの一覧で原版と同じ17項目を確認した。通常幅ではExpressionを選んでCancel、狭幅では一覧をEscで閉じてCancelし、PBendの選択と保存値を確認した。通常幅ではクリックで確定。狭幅では一覧でDownを16回、Returnで選択し、TabでOKへ移動してReturnで確定した。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-18/prepare.py) · [原版とMacの種別一覧](../../local/evidence/ui-fidelity/UIF-03-18/controller-list-comparison.png) · [狭幅のキー選択](../../local/evidence/ui-fidelity/UIF-03-18/narrow-expression-choice.jpg) · [取消し後](../../local/evidence/ui-fidelity/UIF-03-18/main-cancel.jpg)

両幅で赤いLinearと淡黄色のPBend、その直下に灰色の空のExpressionを確認した。各レーンは82 pt、Expression側のマイナスで畳むと22 ptの `PB, Expr` 要約になり、要約の時間領域をダブルクリックすると両レーンが開いた。狭幅でExpressionの空セルをクリックするとその行が淡黄色になり、PBendは青に戻った。別プロセスで畳んだ状態と展開済みの状態をそれぞれ復元した。別起動でPBendのPropertiesを開き、Linear、開始1／2／3／−5、終了2／1／3／67、長さ0／3／0／72、値0→3071を確認した。[900 ptの追加直後](../../local/evidence/ui-fidelity/UIF-03-18/narrow-added.jpg) · [空セル選択後](../../local/evidence/ui-fidelity/UIF-03-18/narrow-expression-focused.jpg) · [要約で復元](../../local/evidence/ui-fidelity/UIF-03-18/reopen-closed.jpg) · [展開済みで復元](../../local/evidence/ui-fidelity/UIF-03-18/reopen-open.jpg) · [別起動のPBend](../../local/evidence/ui-fidelity/UIF-03-18/reopen-pbend-properties.jpg)

両幅の保存は全バイト一致。RIFFリーフの差は第1 Sequenceの `qCCL` にPChannelフィールド0のCC11をPBendの後へ追加した8バイトと件数の更新。PBendの `curl`、元の音符、他Partを確認した。CancelとUndoは入力、Redoと別起動からの無変更保存は追加後のSGPに全バイト一致した。別起動から書き出したSMFは、既存の4音と596件のPitch Bendを含むUIF-03-17のSMFに全バイト一致した。ReleaseビルドとCTest 144件が成功し、ZIP内の実行ファイルは検証候補と一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-18/verification.json) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-18/accessibility.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-18/main/PBend-with-empty-Expression.mid) · [CTest](../../local/evidence/ui-fidelity/UIF-03-18/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-18/release-archive.sha256)

### 受入と残差

種別一覧、Cancel、追加直後の選択とレーン順、開閉、保存・Undo／Redo・別起動を受入。Macの左欄は86 ptでフォントが異なり、`CC: 11 Expressi` まで見える。種別一覧にはスクロールバーの形と幅1 ptの差が残る。図36のOffsetは00:00:03.306、Macで曲線上を右クリックした試験は00:00:01.500。原版の右クリック座標、種別一覧のキー操作、空レーンのSGPは資料で未観測。実音の録音・聴取は未照合。
