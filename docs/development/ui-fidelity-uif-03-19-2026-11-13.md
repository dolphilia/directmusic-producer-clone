# UIF-03-19 ExpressionのInsertと最初の曲線

## 原版の根拠と受入条件

- O。展開した空のExpressionを選びInsertを押すと、行は淡黄色、PBendは青、ステータスは `Start 84, End`。第2小節で (480, 463) から (565, 502) へドラッグすると、赤い下降Sineが選択される。塗りはレーン下端まで続き、黒い枠とハンドルは曲線の上下限に付く。[原版の描画待機](../../legacy/windows/docs/analysis/original-gui/figures/cc-38-expression-draw-mode.jpg) · [原版の確定画面](../../legacy/windows/docs/analysis/original-gui/figures/cc-39-expression-created.jpg) · [枠と塗りの拡大](../../local/evidence/ui-fidelity/UIF-03-19/original-curve-detail.png)
- O。F11では `11 Expression Controller Curve Properties`。Start 2／2／2／0、End 2／4／3／13、Duration 0／2／1／13、値98→36、Sine。後の保存では第1 Sequenceの `curl` に開始4032、長さ1741 ticks、PChannelフィールド0を確認した。[原版のCurve(s)](../../legacy/windows/docs/analysis/original-gui/figures/cc-40-expression-properties.jpg) · [原版の保存と別起動](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#取消保存別プロセスでの確認)
- L。変更前のMac版でDraw Curveを選ぶと待機表示は `Start, End`。85 pt右・39 pt下のドラッグでは開始4032、長さ1917 ticks、値101→34だった。[変更前の待機](../../local/evidence/ui-fidelity/UIF-03-19/before-armed.jpg) · [変更前のCurve(s)](../../local/evidence/ui-fidelity/UIF-03-19/before-properties.jpg)

1. 1280 ptと900 ptで、空のExpressionへのフォーカス、キーでの描画待機、ステータスを確認する。
2. 同じ距離のドラッグで、Sineの形、選択枠・ハンドル、塗りの下端と、Curve(s)の時刻・値を照合する。
3. 保存・Undo／Redo・別起動のSGPを比較し、既存PBendと元の音符、追加したCC11をSMFで確認する。

## 実装とReleaseでの照合

GridなどのSnapを使うときは押下時の位置で始点を揃え、その始点にドラッグ距離をticksへ換算した長さを加える。Snap Noneでは左右のポインター位置を時刻に換算する。CCの縦座標は82 ptの行の上下1 ptを除いた範囲を0〜127へ換算し、端数を切り捨てる。これらの換算は原版の図と保存値から推定した（I）。選択枠は曲線の上下限を囲み、赤い塗りは最下部の内容ピクセルまで描く。CCの描画待機には押下位置から求めたStartを表示する。MacのCCレーンではOption＋Returnで待機に入り、右クリックメニューにもキーを表示した。[Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp) · [ステータスの実装](../../apps/desktop/src/Main.cpp) · [曲線比較（上から原版、変更前、変更後）](../../local/evidence/ui-fidelity/UIF-03-19/curves-comparison.png)

原版は1280×752 px・96 DPI、MacはmacOS 15.6.1・Retina 2倍・1280×828 ptと900×828 pt。子窓最大化、ツールバー2段、停止中、4/4・120 BPM・150 pt／小節。UIF-03-18で保存した空のExpression付きSGPを複製した。両幅でレーン上端から28 pt下のセルを選び、Option＋Returnで `Start 84, End` と淡黄色のExpressionを確認した。85 pt右・39 pt下のドラッグ後は `Curve 00:02.625`。黒い8ハンドルを持つ赤いSineと、その下まで続く塗り、青いPBendを確認した。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-19/prepare.py) · [1280 ptでの待機](../../local/evidence/ui-fidelity/UIF-03-19/final-main-armed.jpg) · [900 ptの確定直後](../../local/evidence/ui-fidelity/UIF-03-19/final-narrow-created.jpg) · [Curve(s)の比較](../../local/evidence/ui-fidelity/UIF-03-19/properties-comparison.png)

両幅と別起動のCurve(s)で、開始2／2／2／0、終了2／4／3／13、長さ0／2／1／13、値98→36、Sineを確認した。SGPで異なるRIFFリーフは第1 Sequenceの `curl`。PChannelフィールド0に開始4032・終了5773・長さ1741 ticksのCC11が1件加わった。元のPBendの `curl`、4音とレーン宣言は入力と一致。Undoは入力、Redoと別起動後の保存は確定後のSGPと全バイト一致した。[別起動のExpression](../../local/evidence/ui-fidelity/UIF-03-19/final-reopen-properties.jpg) · [別起動のPBend](../../local/evidence/ui-fidelity/UIF-03-19/reopen-pbend-properties.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-19/verification.json)

既存のPBend描画も150 pt／小節で確認した。Gridで73 pt右・29 pt上に描いたSGPはUIF-03-15の保存と全バイト一致し、開始1152・終了2647 ticks、値0→5938。Snap Noneで同じ座標を使うと開始1341・終了2836 ticksになった。[PBendの回帰](../../local/evidence/ui-fidelity/UIF-03-19/pbend-properties.jpg) · [Snap Noneの回帰](../../local/evidence/ui-fidelity/UIF-03-19/pbend-none-created.jpg)

別起動のSMFでは、既存の4音と596件のPitch Bendが前ケースと一致し、CC11が64件加わった。4032 ticksで98、丸め後の36に5676 ticksで到達し、61440 ticksでMacの既定値0へResetした。別プロセスで編集前後の0〜6144 ticksを48 kHz・16 bit stereo WAVに書き出した。CC11開始前の126,000 framesは全バイト一致し、開始後のD5が鳴っている2区間では左チャンネルのRMSが編集前の88.4％、68.1％になった。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルは検証済みのものと一致した。[別起動のSMF](../../local/evidence/ui-fidelity/UIF-03-19/final-main/Expression-first.mid) · [編集前のWAV](../../local/evidence/ui-fidelity/UIF-03-19/initial.wav) · [編集後のWAV](../../local/evidence/ui-fidelity/UIF-03-19/created.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-19/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-19/release-archive.sha256)

### 受入と残差

待機表示、最初のSine、曲線と塗り、Curve(s)の時刻と値、保存・Undo／Redo・別起動を受入。原版のInsertに対応するMac操作にはOption＋Returnを採用した。原版のOffsetは待機時3.800秒・確定時2.733秒、Macは3.807秒・2.740秒だった。Curve(s)のFlipボタン、原版の押下中の表示とCC11のReset値、実音の録音・聴取は未照合。[原版の待機表示](../../local/evidence/ui-fidelity/UIF-03-19/original-armed-status.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-19/accessibility.json)
