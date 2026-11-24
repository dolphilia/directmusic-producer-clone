# UIF-03-34 白い領域からのInsert

## 原版と比較条件

図25では、追加2小節の右にある白い領域でコンテキストメニューを開いても、追加小節のB4が選択されたまま。Cut、Copy、Delete、Insertが有効で、Pasteは無効。図26ではInsertを選ぶと、第1小節の先頭のB4に選択が移る。PropertiesはStart `1:1:1:0`、End `1:1:2:-1`、Duration `0:0:1:-1`、Velocity 100。Note表示は `00:00.000`、カーソルは先頭の1グリッド後ろでOffsetは `00:00:00.125`。保存解析では、追加されたB4の論理・実時刻は0、Offset 0、長さ191。原版のSGP実体はcheckoutにないため、本文の保存解析と照合した。[原版の本文と保存解析](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#ピックアップと追加小節での編集) · [図25](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-25-outside-menu.jpg) · [図26](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-26-outside-insert.jpg)

UIF-03-33で保存した4/4・4分割、本体4小節、ピックアップ1・追加2、Repeat 0、前後のC5とB4を含むProjectを複製した。Macは15.6.1、Retina 2倍、子窓最大化、Snap Grid、停止中。1280×828 ptは96 pt／小節。900×828 ptでは同じ倍率の右端まで横スクロールすると追加格子が画面右端に接したため、横ズームを1段下げて約77 pt／小節にした。修正前は白い領域で選択が外れ、Insert Noteで本体末尾の `4:4:4:0`（12096 ticks）にB4が入った。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-34/prepare.py) · [修正前の挿入](../../local/evidence/ui-fidelity/UIF-03-34/before-insert.jpg)

## 修正と照合

展開したピアノロールで、描画と同じPart終端を使って右の白い領域を判定する。そこでコンテキストメニューを開くと、そのPartで選択していたノートと編集カーソルを保持する。Insertを選ぶと、Partの入力音高で本体先頭にノートを作成し、挿入後の編集カーソルを1グリッド進める。メニューの項目順と区切りを図25に合わせた。メニュー枠の幅は原版約226 pxに対しMacは約226 pt。MacのCutなどにはCommand表記を使い、Mac版で未実装のDelete Track(s)は無効表示にした。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [原版とMacの比較](../../local/evidence/ui-fidelity/UIF-03-34/outside-comparison.png)

両幅で追加小節のB4を選択して白い領域を右クリックした。B4の赤い選択とCut、Copy、Delete、Insertの有効状態を確認し、通常幅ではEsc後にも選択と2音が残った。Insertを選ぶと、B4が第1小節の先頭で選択され、元の2音は元の位置に残った。PropertiesのStart、End、Duration、VelocityとNote時刻、および挿入直後のOffset 125 msを照合。通常幅でUndoしたSGPは入力と全バイト一致し、Redo後、狭幅、別プロセスで再保存したSGPは互いに全バイト一致した。挿入で変わったのは `evtl` だけで、PChannel保存値0、B4（59）、論理・実時刻0、Offset 0、長さ191、Velocity 100のレコードが1件増えた。[狭幅のメニュー](../../local/evidence/ui-fidelity/UIF-03-34/narrow-menu.jpg) · [別起動のProperties](../../local/evidence/ui-fidelity/UIF-03-34/reopen-properties.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-34/verification.json)

別プロセスで保存済みProjectを先頭から再生し、48 kHzのCore Audio callbackで1回目6687、再演奏までの累計13374非ゼロフレームを確認した。各停止後のピークは0。0〜12288 ticksの48 kHz WAVは両方とも384000フレームで、元の2音の対照は無音、3音の保存物では先頭のフレーム1〜6687が非ゼロ。保存済みの3音をSMFに書き出す操作では、負のピックアップ時刻を移動する必要があるという既存のエラーを確認した。Releaseのビルド、CTest 144件、候補ZIPの展開検査と実行ファイルの一致を確認した。[Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-34/callback.json) · [SMFのエラー](../../local/evidence/ui-fidelity/UIF-03-34/reopen-midi-limit.jpg) · [CTest](../../local/evidence/ui-fidelity/UIF-03-34/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-34/release-archive.sha256)

## 受入と残差

図25・26のメニュー入口、選択保持、Insertと3音の保存・別起動を受入。メニューを開く前に追加小節のB4をクリックしたMacでは、開いている間のOffsetは8秒。図25では0秒で、挿入直後の125 msは一致する。Propertiesのタブ数と位置、Delete Track(s)の有効状態、経過表示に差が残る。Windows原版での再試験と音響録音・聴取は未検証。図27の原版の自然終了時刻はTransportの照合に引き継ぐ。
