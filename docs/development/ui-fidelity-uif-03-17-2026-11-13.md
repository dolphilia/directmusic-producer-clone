# UIF-03-17 PBendのType一覧とLinear

## 原版の根拠と受入条件

- O。Type一覧は114×57 pxで、Sine、Logarithmic、Exponential、Instant、Linearの順。初期のSineを青く表示する。Linearを選ぶと選択中の赤い曲線の上辺が直線になり、始点・終点の値はそのまま。後のSGPと別起動では、開始1147、長さ2376 ticks、値0→3071のLinearを確認した。[Type一覧](../../legacy/windows/docs/analysis/original-gui/figures/cc-29-curve-types.jpg) · [原版のLinear](../../local/evidence/ui-fidelity/UIF-03-17/original-linear.png) · [原版の保存と別起動](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#取消保存別プロセスでの確認)
- L。変更前のMacでは391×200 ptのPropertiesでType欄が約145 pt。短いProperties窓で開いた標準ポップアップの一覧をComputer Useの画面とアクセシビリティから取得できなかった。Esc後にSineを保持した。[変更前のType欄](../../local/evidence/ui-fidelity/UIF-03-17/before-types.jpg)

1. 1280 ptと900 ptの本体でType一覧の順序、選択中の行、Escと確定を照合する。391×200 ptの通常幅と320×200 ptの狭いProperties窓で全項目へ到達できることを確認する。
2. Linearを選び、直線の上辺と赤い選択、始点・終点、Resetと保存値を照合する。Undo／Redoと別起動で曲線を復元する。
3. Type以外のSGPのバイトと、別起動から書き出したSMFの開始・終点・途中のPitch Bendを比較する。

## 実装とReleaseでの照合

CC種別選択で使っていた一覧を共通化し、Typeにも適用した。Typeは高さ11 ptの5行と上下各1 ptの枠を表示し、青で選択を示す。391×200 ptのPropertiesでは原版の採寸に合わせて一覧を114×57 ptにした。320×200 ptでは他の入力欄との間隔を取るため幅を94 ptにし、5項目すべてを表示した。Linearの上辺は始点と終点を結ぶ線分で描く。[共通一覧](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Curve(s)の配置](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp) · [Typeの比較画像（左から原版、Mac通常幅、Mac狭幅）](../../local/evidence/ui-fidelity/UIF-03-17/type-comparison.png)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、ツールバー2段、停止中、4/4・120 BPM・150 pt／小節。UIF-03-16で保存した3 PartのSGPを入力にした。両幅で一覧は Sine、Logarithmic、Exponential、Instant、Linear の順で開き、Sineが青。EndでLinearへ移動してEscを押すとSineとType欄へのフォーカスが戻った。1280 ptではクリック、900 ptではSpace・End・ReturnでLinearを確定。900 ptでAdd New CC Trackも開き、PBendから始まる17行、Endで127への移動、EscとダイアログのCancelを確認した。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-17/prepare.py) · [Typeの取消し](../../local/evidence/ui-fidelity/UIF-03-17/main-cancel.jpg) · [狭幅でLinearを選択](../../local/evidence/ui-fidelity/UIF-03-17/narrow-key-end.jpg) · [CC種別一覧の回帰](../../local/evidence/ui-fidelity/UIF-03-17/narrow-controller-list.jpg)

選択中のPBendは赤と黒いハンドルを保ち、上辺を直線で描いた。両幅と別起動の画面で上辺を4か所採寸し、同じ座標を確認した。Curve(s)の開始1／2／3／−5、終了2／1／3／67、長さ0／3／0／72、値0→3071と、Enable Reset、値0、期間19／2／2／0を照合。両幅のSGPで変わったのは曲線種別の1バイト（先頭から361、4→0）。取消しとUndoは入力、Redoと別起動後の保存はLinearの保存物と全バイト一致した。ProjectとSegment2も入力に一致した。[曲線の比較画像（上から原版のLinear、MacのSine、MacのLinear）](../../local/evidence/ui-fidelity/UIF-03-17/curve-comparison.png) · [別起動のLinear](../../local/evidence/ui-fidelity/UIF-03-17/reopen-linear.jpg) · [別起動のReset](../../local/evidence/ui-fidelity/UIF-03-17/reopen-reset.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-17/accessibility.json)

別起動のSMFは元の4音と596件のPitch Bendを含む。1147 ticksで8192、3523 ticksで11263、63811 ticksで8192へのResetを確認した。Resetより前の各サンプルは始点と終点の直線補間に一致した。1743 ticksではSineの8645に対してLinearは8962、2927 ticksでは10810に対して10493だった。ReleaseビルドとCTest 144件が成功し、ZIP内の実行ファイルは検証候補と一致した。[SMF](../../local/evidence/ui-fidelity/UIF-03-17/main/PBend-linear.mid) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-17/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-17/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-17/release-archive.sha256)

### 受入と残差

Typeの5項目、Linearの上辺、始点・終点・Reset、取消しと確定、保存・Undo／Redo・別起動を受入。原版画像では開いた一覧の右上にも矢印が見える。Macでは一覧をType欄の下に表示し、矢印はType欄に残る。原版のキー操作と取消し後のフォーカスは未観測。今回の発音確認はSMFのイベントまでで、実音の録音・聴取は未照合。
