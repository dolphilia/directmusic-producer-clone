# UIF-03-37 ピックアップのC5をStart TimeのBarで本体へ移動

## 原版と比較条件

図33のC5はStart `0:3:4:0`、End `0:4:1:-1`。図34でStart TimeのBarの上矢印を押すと `1:3:4:0`、End `1:4:1:-1` になり、Duration `0:0:1:-1` とVelocity 100はそのまま。ノートは選択色のまま第1小節へ移り、Noteは `-00:00.625` から `00:01.375` へ変わる。赤いカーソルとOffset `-00:00:00.562` はピックアップのクリック位置に残る。本文の保存解析はC5の実開始2112 ticksを示す。参照先の原版SGP実体とBelongs to Beatの全欄は確認できない。[原版の操作と保存解析](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#ピックアップと追加小節での編集) · [図33](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-33-pickup-reselected.jpg) · [図34](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-34-move-pickup.jpg)

UIF-03-36のClocktime 8秒、4/4・4分割、ピックアップ1・追加1、3音のProjectを複製。macOS 15.6.1、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／小節、停止中、Snap Grid。どちらの幅でもC5を選択し、F11のSequence PropertiesからStart TimeのBarを1回上げた。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-37/prepare.py)

## 照合結果

両幅でStart、End、Duration、Velocity、Note、編集カーソルとOffsetは図33・34の遷移に一致した。現行コードで成立したため実装変更は不要だった。図33・34のC5の移動距離は約96 px。Macでも192実ピクセル＝96 ptで、カーソルはx=680のまま。右端x=1694と左のピックアップ1小節が維持され、本体先頭と追加小節のB4は元の位置に残った。通常幅でUndoしたSGPは入力と全バイト一致し、Redo後、狭幅、別プロセスでの再保存も互いに全バイト一致した。別起動で移動先のC5を選び、同じPropertiesを確認した。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-03-37/move-comparison.png) · [狭幅の確定後](../../local/evidence/ui-fidelity/UIF-03-37/narrow-after-grid.jpg) · [別起動のProperties](../../local/evidence/ui-fidelity/UIF-03-37/reopen-c5-properties.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-37/accessibility.json)

SGPで変化したのは `evtl` のC5の論理時刻0→3072と、論理時刻順に並べ直したレコード順。C5の符号付きOffset −960を保持したため、実開始は2112 ticks。長さ191、Velocity 100と2つのB4のレコードを維持し、Clocktimeと追加範囲のチャンクも一致した。原版の論理時刻と符号付きOffsetの内訳は未照合。別起動後に書き出したSMFのNote On／OffはB4が0／191、C5が2112／2303、追加小節のB4が13056／13247 ticksだった。[独立検査](../../local/evidence/ui-fidelity/UIF-03-37/verification.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-37/moved.mid)

同じ別プロセスで先頭から再演奏し、48 kHzのCore Audio callbackで13374非ゼロフレーム、本体末尾12288 ticks・8秒での自然終了と終了後のピーク0を確認した。48 kHzの本体範囲WAVは384000フレーム。先頭B4の区間は前ケースと一致し、C5の非ゼロ区間はフレーム66001〜72687だった。Releaseビルドを確認し、CTest 144件が成功。候補ZIPは展開検査と実行ファイルの一致を確認した。[Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-37/callback.json) · [本体範囲WAV](../../local/evidence/ui-fidelity/UIF-03-37/moved-body.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-37/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-37/release-archive.sha256)

## 受入と残差

図33・34のBarスピン、移動先、選択とOffset保持、Undo／Redo、保存・別起動を受入。浮動Propertiesの位置・タブ数とスピンの描画には原版との差が残る。Windowsでの再試験と音響録音・聴取は未検証。追加小節のB4の移動はUIF-03-38で扱う。
