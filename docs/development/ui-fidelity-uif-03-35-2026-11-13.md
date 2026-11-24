# UIF-03-35 ノートを残したまま追加範囲の縮小を確定

## 原版と比較条件

原版の図28はSequence Track PropertiesのPartからChangeを開いた状態。追加2・ピックアップオンを表示する。図29でSegment Lengthに追加0・オフを入力し、図30で警告なしに確定すると、左1小節と右1小節が残る。3音と本体4小節はそのまま。図31で再表示したLengthは追加1・オン、4 Measures、8秒。原版のSGP実体はcheckoutにないため、3音の保存値は本文の解析を根拠にした。[原版の操作と保存解析](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#ピックアップと追加小節での編集) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-28-track-change-dialog.jpg) · [図29](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-29-reduce-pending.jpg) · [図30](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-30-reduction-rendered.jpg) · [図31](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-31-reopen-reduced.jpg)

UIF-03-34で保存した4/4・4分割、本体4小節、追加2、ピックアップ1、Repeat 0、開始時刻 −960・0・13056 ticksの3音を複製した。macOS 15.6.1、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／小節、停止中。修正前の確定では設計チャンク `qExB` がなくなり、Lengthの再表示は0・オフ。3音は残ったが、灰色の格子は前後の音符の端まで縮んだ。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-35/prepare.py) · [修正前の格子](../../local/evidence/ui-fidelity/UIF-03-35/before-reduced.jpg)

## 実装と照合

Segment LengthとPartのChangeが使う保存処理で、追加範囲を縮小するときに、そのPartのイベントを収める小節数を下限にした。左側は最も早い実開始、右側は最も遅い実終了で計算する。小節途中で終わるSegmentでは、Timelineの描画と同じく本体終端と次の小節線との距離を保って数える。CCにも同じ下限を適用するのはMac側の判断で、原版資料が示すのはノートでの挙動。既存の形式試験に、別Partの空の範囲は消せることと、小節途中の本体からちょうど追加1小節で終わる音を確認する検査を加えた。[保存処理](../../modules/formats/src/segment_edit.cpp) · [形式の回帰試験](../../tests/segment_edit_tests.cpp)

通常幅でPartのChangeから2・オンを確認し、Segment Lengthで0・オフをOK。狭幅ではEsc後に2・オンへ戻り、再入力をReturnで確定した。両幅とも警告なしで4 BarsのPropertiesへ戻り、再表示で1・オン。ピアノロールの右端はx=1886からx=1694実ピクセルへ縮み、左の灰色96 ptは残った。原版の右端の変化もx=946からx=850へ96 px。本体はMacのx=734〜1502実ピクセルのまま4小節で、ルーラー・TimeSig・Markerは本体に収まった。[格子の比較](../../local/evidence/ui-fidelity/UIF-03-35/grid-comparison.png) · [ダイアログの比較](../../local/evidence/ui-fidelity/UIF-03-35/dialog-comparison.png) · [狭幅の確定後](../../local/evidence/ui-fidelity/UIF-03-35/narrow-reduced.jpg)

通常幅でUndoしたSGPは縮小前と全バイト一致。Redo後、狭幅、別プロセスで開き直してLengthとChangeで無変更OKした後のSGPも互いに全バイト一致した。変更は `qExB` の追加2→1だけ。`segh` の本体12288 ticks、Start 0、Repeat 0、Loop境界0〜12288と、3音を含む `evtl` は全バイト一致した。別起動でC5と追加小節のB4を選び直し、Propertiesに `0:3:4:0` と `5:2:1:0`、Noteに `-00:00.625` と `00:08.500` を確認した。[別起動のLength](../../local/evidence/ui-fidelity/UIF-03-35/reopen-length.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-35/accessibility.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-35/verification.json)

本体0〜12288 ticksの48 kHz WAVは384000フレームで、縮小前後と前ケースのWAVが全バイト一致。別起動で先頭から再演奏し、Core Audio callbackの1回目は6687、再演奏までの累計は13374非ゼロフレーム、各停止後のピークは0。Releaseビルド、CTest 144件、候補ZIPの展開検査と実行ファイルの一致を確認した。[Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-35/callback.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-35/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-35/release-archive.sha256)

## 受入と残差

図28〜31のChangeの初期値、0・オフの入力、1・オンへの確定、3音の保持、Undo／Redo、保存・別起動を受入。原版のPartにある配色ボタン、浮動Propertiesの配置と枠に差が残る。Windows原版での再試験と音響録音・聴取は未検証。Clocktime 8秒での保存と別起動はUIF-03-36で扱う。
