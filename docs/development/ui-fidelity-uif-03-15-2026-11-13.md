# UIF-03-15 PBendの描画の入口と初回曲線

## 原版の根拠と受入条件

- O。4/4、約150 px／小節、停止中。展開したPBendの空セルではDraw CurveとPropertiesが有効。描画待機時は淡黄色のレーンとステータスバーの `Start, End`、確定後は選択曲線が赤、外接枠とハンドルが黒で、ステータスバーに `Curve 00:00.750` が出る。[原版のメニューとProperties](../../local/evidence/ui-fidelity/UIF-03-15/original-properties.png) · [ハンドル](../../local/evidence/ui-fidelity/UIF-03-15/original-handles.png) · [待機中](../../local/evidence/ui-fidelity/UIF-03-15/original-draw-status.png)
- O。最初の保存はPChannelフィールド0、開始1152、長さ1495 ticks、Sine、画面上のPBend 0→5938、SGPでは8192→14130。Curve(s)にBar／Beat／Grid／Tickの3行、ResetにEnable Reset、値0、期間19／2／2／0。Reset期間の原版SGP本体はcheckoutに含まれていない。[原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#pbend-の描画とハンドル)
- L。変更前のMacではステータスバーに描画待機が出ず、選択枠のハンドルは始点と終点の2つ。試験ドラッグで0→6420、Propertiesの時刻は1欄、Resetはticksで表示された。[変更前のCurve(s)](../../local/evidence/ui-fidelity/UIF-03-15/before-properties.jpg) · [変更前のReset](../../local/evidence/ui-fidelity/UIF-03-15/before-reset.jpg)

1. 両幅で空のPBendのメニュー、待機表示、中心線から右上へ描いたSineと選択枠を確認する。
2. Curve(s)とResetの初期値を照合する。操作後のSGPと再起動後のPropertiesを確認し、原版の画面とSGPで確認できる範囲を記録する。
3. 元のノートと他のPartのデータを比較し、保存した曲線を含む別起動から再生または書き出しを照合する。

## 実装とReleaseでの照合

展開レーンのメニューを原版の順序にし、図18の条件でSelect All、Add New CC Track、Delete CC Track、Draw Curve、Propertiesを有効にした。空レーンのPropertiesでは曲線名と無効な入力欄を表示した。Macで追加した空のレーン宣言をDelete CC Trackで取り除き、Ctrl+Zの保存が入力と全バイト一致することを900 ptで確認した。[メニューの実装](../../apps/desktop/src/editors/Timeline.cpp) · [1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-03-15/main-menu.jpg) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-03-15/narrow-menu.jpg)

ステータスバーは描画待機中に `Start, End`、確定後に `Curve 00:00.750` を表示した。82 ptのPBendレーンは上下1 ptを除いて値に対応させ、中心線から29 pt上へのドラッグで終点値5938を得た。確定したSineを赤く塗り、外接枠の8箇所に黒いハンドルを描く。MacはmacOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、4/4・120 BPM・20小節。UIF-03-14の3 Partと空のPBendを複製した。横ズームは変更前の150 pt／小節から約149.7 pt／小節に調整し、Retinaの整数座標で原版と同じ終点tickを照合した。[待機中](../../local/evidence/ui-fidelity/UIF-03-15/main-armed.jpg) · [1280 ptの確定](../../local/evidence/ui-fidelity/UIF-03-15/main-created.jpg) · [900 ptの確定](../../local/evidence/ui-fidelity/UIF-03-15/narrow-created.jpg) · [検証用設定](../../local/evidence/ui-fidelity/UIF-03-15/prepare.py)

Curve(s)とResetにはBar／Beat／Grid／Tickの数値欄とスピンを配置した。391×200 ptのPropertiesで、以下の値を別起動でも確認した。900 ptで終点のTickを−41→−40→−41と変更できた。表示の初期化時とタブ切替後に、入力欄の文字とアクセシビリティ上の値を照合した。[Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [原版とMacの同倍率比較](../../local/evidence/ui-fidelity/UIF-03-15/properties-comparison.png) · [別起動のCurve(s)](../../local/evidence/ui-fidelity/UIF-03-15/final-properties.jpg) · [別起動のReset](../../local/evidence/ui-fidelity/UIF-03-15/final-reset.jpg)

| 欄 | 表示 |
| --- | --- |
| Start Time | 1／2／3／0 |
| End Time | 1／4／3／−41 |
| Duration | 0／2／0／−41 |
| Start Value、End Value、Type | 0、5938、Sine |
| Enable Reset、Reset Value、Reset Duration | オン、0、19／2／2／0 |

SGPは両幅と別起動後の保存で全バイト一致した。変更は第1 Sequenceの `curl` 1件で、PChannelフィールド0、開始1152・長さ1495 ticks、値8192→14130。元の4音、他のRIFFリーフ、ProjectとSegment2は入力と一致した。別起動のSMFには元の4音と371件のPitch Bendがあり、1152 ticksで8192から始まり、丸め後の最大値14130に2638 ticksで到達し、62935 ticksで8192に戻った。曲線自体の終点は2647 ticks。ReleaseビルドとCTest 144件が成功し、ZIP内の実行ファイルが検証候補と一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-15/verification.json) · [SGPとSMFのSHA-256](../../local/evidence/ui-fidelity/UIF-03-15/output.sha256) · [SMF](../../local/evidence/ui-fidelity/UIF-03-15/main/PBend-verification.mid) · [CTest](../../local/evidence/ui-fidelity/UIF-03-15/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-15/release-archive.sha256)

### 受入と残差

描画への入口、待機と確定の表示、最初のSine、Curve(s)／Resetの初期値、保存と別起動を受入。PBendの既定Reset Durationは、原版の画面の19／2／2／0から60288 ticksと読み、Segment終端と曲線開始の差で設定した。原版SGPのReset Durationフィールドは未照合。描画はメニューから検証し、原版のInsertキー、端点以外のハンドル操作、Flip、曲線を含むレーンの削除、音響出力は今回未照合。確定直後のOffsetは原版図20で00:00:00.866、Macで00:00:00.750だった。[原版の確定後のステータス](../../local/evidence/ui-fidelity/UIF-03-15/original-created-status.png) · [操作のアクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-15/accessibility.json)
