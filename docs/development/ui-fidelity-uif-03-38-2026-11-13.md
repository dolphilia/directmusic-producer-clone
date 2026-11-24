# UIF-03-38 追加小節のB4をStart TimeのBarで本体へ移動

## 原版と比較条件

図35では追加小節のB4を選び、Sequence PropertiesのStart TimeのBarを5から4へ下げる。移動後はStart `4:2:1:0`、End `4:2:2:-1`、Duration `0:0:1:-1`、Velocity 100。選択された赤いB4は第4小節へ移る。赤いカーソルは追加小節のクリック位置に残り、Noteは `00:06.500`、Offsetは `00:00:08.562`。本文の保存解析はB4の実開始9984 ticksを示す。参照先の原版SGP実体とBelongs to Beatの全欄は確認できない。[原版の操作と保存解析](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#ピックアップと追加小節での編集) · [移動前の図34](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-34-move-pickup.jpg) · [移動後の図35](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-35-move-extension.jpg)

UIF-03-37の保存から、Clocktime 8秒、4/4・4分割、ピックアップ1・追加1、B4・C5・B4の3音を含むProjectを複製した。macOS 15.6.1、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／小節、停止中、Snap Grid。修正前からBar操作と保存時刻は一致したが、ノートをクリックしたときの編集カーソルが本体終端に制限され、移動直後もOffsetは8秒だった。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-38/prepare.py) · [修正前の画面](../../local/evidence/ui-fidelity/UIF-03-38/main-after-grid.jpg)

## 修正と照合

Sequenceのノートを単独クリックしたときの編集カーソルに、表示中のPartの終端を適用した。停止中など編集カーソルを示すOffsetは、符号を保ち、ミリ秒未満を切り捨てる。編集位置の表示規則は図33・35の負・正各1点からの近似。再生中に演奏位置を表示するOffsetは従来の丸めを使う。[クリック位置](../../apps/desktop/src/editors/Timeline.cpp) · [Offset表示](../../apps/desktop/src/Main.cpp)

両幅で追加小節のB4をクリックし、F11からStart TimeのBarの下矢印を1回押した。Start、End、Duration、Velocityを照合。ノートは192実ピクセル＝96 pt左へ移って選択色を保ち、クリック位置のカーソルはx=1556、13152 ticks、Offset 8.562秒のまま。Noteは8.500秒から6.500秒へ変わった。前後の灰色の格子と本体4小節、先頭のB4とC5の位置は同じ。別起動で移動後のB4を選び、Propertiesを確認した。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-03-38/move-comparison.png) · [狭幅の移動後](../../local/evidence/ui-fidelity/UIF-03-38/narrow-moved.jpg) · [別起動のProperties](../../local/evidence/ui-fidelity/UIF-03-38/reopen-b4-properties.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-38/accessibility.json)

UndoのSGPは入力と全バイト一致し、修正前の移動後、Redo後、狭幅、別プロセスで再保存したSGPも互いに全バイト一致した。差分は `evtl` の対象B4の論理時刻13056→9984だけ。Offset 0、実開始9984、長さ191、Velocity 100、他の2音のレコード、`segh` と `qExB` を確認した。別起動後のSMFのNote On／OffはB4が0／191、C5が2112／2303、移動後のB4が9984／10175 ticks。[独立検査](../../local/evidence/ui-fidelity/UIF-03-38/verification.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-38/moved.mid)

別プロセスで先頭から再演奏し、48 kHzのCore Audio callbackで20061非ゼロフレーム、12288 ticks・8秒での自然終了と終了後のピーク0を確認した。48 kHzの本体範囲WAVは384000フレーム。前ケースと最初の6.5秒のPCMが一致し、移動後のB4はフレーム312001〜318687で非ゼロ。ReleaseのビルドとCTest 144件が成功し、候補ZIPの展開検査と実行ファイルの一致を確認した。[Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-38/callback.json) · [本体範囲WAV](../../local/evidence/ui-fidelity/UIF-03-38/moved-body.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-38/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-38/release-archive.sha256)

## 受入と残差

図35のBarスピン、移動後の表示・カーソル、前後の格子、Undo／Redo、保存と別起動を受入。Propertiesの配置・タブ数・スピンの描画には差が残る。原版の論理時刻とOffsetの内訳、Windowsでの再試験、音響録音・聴取は未照合。図36の追加範囲解除はUIF-03-39で扱う。
