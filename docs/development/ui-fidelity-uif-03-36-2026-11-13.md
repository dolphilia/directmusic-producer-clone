# UIF-03-36 縮小後のSegmentをClocktime 8秒で保存

## 原版と比較条件

図32ではProjectを開き直すと、Lengthボタンは `0:08:000`、Segment LengthはClocktime 0分8秒0ミリ秒、換算4 Measures、追加1・ピックアップオン。図33でピックアップのC5を選ぶと、Start `0:3:4:0`、End `0:4:1:-1`、Duration `0:0:1:-1`、Velocity 100、Note `-00:00.625`。赤いカーソルはC5内のクリック位置で、Offsetは `-00:00:00.562`。保存資料に記載された音楽長12288 ticksと参照時間長80000000を基準にした。原版のSGP実体はcheckoutにない。[原版の操作と保存解析](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#ピックアップと追加小節での編集) · [図32](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-32-clocktime-reopened.jpg) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-33-pickup-reselected.jpg)

UIF-03-35で保存した4/4・4分割、本体4小節、追加1・ピックアップ1、Repeat 0、3音のProjectを複製した。macOS 15.6.1、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／小節、停止中。修正前もClocktimeへの切替と保存値は一致した。Lengthボタンは `0:08.000`、C5を選択したときの編集カーソルは本体先頭で、Offsetは0だった。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-36/prepare.py) · [修正前のLengthボタン](../../local/evidence/ui-fidelity/UIF-03-36/main-properties.jpg) · [修正前のC5選択](../../local/evidence/ui-fidelity/UIF-03-36/before-c5-grid.jpg)

## 修正と照合

Lengthボタンとダイアログの換算表示でミリ秒区切りをコロンに統一した。ノートを単独クリックしたときはPartの左端まで編集カーソルを移せるようにした。負のOffsetは絶対値のミリ秒未満を切り捨て、符号を付ける。切り捨ては図33の1点を根拠とする近似。[Lengthの表示](../../apps/desktop/src/editors/SegmentCreation.cpp) · [クリック位置](../../apps/desktop/src/editors/Timeline.cpp) · [Offset表示](../../apps/desktop/src/Main.cpp)

通常幅でClocktimeへ切り替えると、0分8秒0ミリ秒が入り、Measuresの入力は無効、換算は4 Measuresになった。OK後のLengthボタンは `0:08:000`。狭幅ではEscで4 Barsに戻り、再入力をReturnで確定した。別プロセスでClocktime 8秒、追加1・ピックアップオンを復元。両幅の格子はx=542から、前1小節、本体4小節、後1小節の順で、実ピクセルの境界はx=734、1502、1694。クリック後、赤いカーソルは本体先頭x=734から左のx=680へ移り、Note `-00:00.625`、Offset `-00:00:00.562` を表示した。別起動でC5と追加小節のB4を選び直し、Propertiesの開始・終了時刻を照合した。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-03-36/clock-comparison.png) · [狭幅のC5](../../local/evidence/ui-fidelity/UIF-03-36/narrow-c5-grid.jpg) · [別起動のC5](../../local/evidence/ui-fidelity/UIF-03-36/reopen-c5-grid.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-36/accessibility.json)

修正前のClocktime保存、修正後の両幅、別起動してLengthを無変更で確定した後のSGPは全バイト一致した。小節指定のSGPとの差は `segh` の参照時間長80000000（100 ns単位）とClocktimeビットだけ。音楽長12288 ticks、Start 0、Loop 0〜12288、追加1とピックアップ1、3音の実開始 −960・0・13056 ticksを確認した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-36/verification.json)

別プロセスで保存済みProjectを先頭から再生し、48 kHzのCore Audio callbackで1回目6687、再演奏までの累計13374非ゼロフレーム、停止後のピーク0を確認した。0〜12288 ticksの48 kHz WAVは384000フレームで、切替前のWAVと全バイト一致。ReleaseのビルドとCTest 144件が成功し、候補ZIPの展開検査と実行ファイルの一致を確認した。[Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-36/callback.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-36/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-36/release-archive.sha256)

## 受入と残差

図32・33のClocktime 8秒、2種類の保存長、別起動の前後の格子とC5のProperties、クリック位置のOffsetを受入。浮動Propertiesの配置・タブ数とラジオの描画には差が残る。Windows原版での再試験と音響録音・聴取は未検証。ピックアップのC5をStart TimeのBarから本体へ移す操作はUIF-03-37で扱う。
