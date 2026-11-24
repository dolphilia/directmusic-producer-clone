# UIF-03-33 ピックアップと追加小節でのノート挿入

## 原版と比較条件

図23・24では、Repeatを0に戻し、SnapをGridにして、ピックアップのC5と最初の追加小節のB4を挿入している。C5のStart Timeは `0:3:4:0`、End Timeは `0:4:1:-1`。B4は `5:2:1:0` から `5:2:2:-1`。ステータスのNoteはそれぞれ `-00:00.625` と `00:08.500`。保存値は原版資料の解析表と照合した。原版のSGP実体はcheckoutにない。[原版の操作と保存解析](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#ピックアップと追加小節での編集) · [図23](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-23-pickup-note.jpg) · [図24](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-24-extension-note.jpg)

UIF-03-32で保存した4/4・4分割、4小節、TimeSigと空のMarkerおよびSequence Part、ピックアップ1・追加2のProjectを複製した。macOSのReleaseを停止状態で開き、1280×828 ptと900×828 pt、Retina 2倍、96 pt／小節、子窓最大化で比較した。修正前はピックアップのC5のセルから挿入すると、本体の最初のセルに出てNoteが `00:00.000` になった。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-33/prepare.py) · [修正前の挿入](../../local/evidence/ui-fidelity/UIF-03-33/before-insert.jpg)

## 修正と照合

ピアノロールの空セルをクリックしたときの位置決めと挿入に、描画と同じPartの開始・終端を使うようにした。ピックアップの負の実時刻は、符号付き16 bitで表せる範囲では論理時刻0と負のOffsetに保存する。それより手前ではOffsetを下限とし、残りを符号付き論理時刻に入れて実時刻を保つ。追加小節は既存のSequenceノートと同じ形式で保存する。`segh` の本体長、StartとLoopは挿入時に更新しない。[Timeline](../../apps/desktop/src/editors/Timeline.cpp)

通常幅はセルのコンテキストメニュー、狭幅はセルをクリックしてEditメニューからのInsert Noteと、空セルのダブルクリックを使った。いずれもC5とB4が対象の灰色のセルに出て、F11のSequence PropertiesでStart、End、Duration `0:0:1:-1`、Velocity 100を確認した。MacのComputer Useでは物理Insertキーの送信が未対応だった。通常幅でUndoを2回行い、2音→C5→空の順に戻した。Redoを2回行うと空→C5→2音の順に復元した。空に戻したSGPはRepeat 0の直後と全バイト一致した。別プロセスでは保存した2音を選び直し、同じPropertiesとNote表示を確認した。[原版とMacの画面比較](../../local/evidence/ui-fidelity/UIF-03-33/notes-comparison.png) · [狭幅での挿入](../../local/evidence/ui-fidelity/UIF-03-33/narrow-saved.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-33/accessibility.json)

| ノート | 論理時刻 | Offset | 実開始 | 長さ | PChannel（保存値） | Velocity |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| C5（60） | 0 | −960 | −960 | 191 | 0 | 100 |
| B4（59） | 13056 | 0 | 13056 | 191 | 0 | 100 |

通常幅のRedo後、狭幅、別起動後の再保存SGPは全バイト一致した。Repeat 0を保存した対照から変化したデータは `evtl` の2レコード。12288 ticksの本体長、Start 0、保存されていたLoop境界0〜12288、ピックアップ1・追加2を確認した。PROの差は参照ファイルの `filh` 内の時刻・サイズ欄。0〜12288 ticksの範囲WAVは空Partと全バイト一致し、48 kHzで384000フレームの無音だった。Releaseのビルド、CTest 144件、候補ZIPの展開検査と実行ファイルの一致を確認した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-33/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-33/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-33/release-archive.sha256)

## 受入と残差

図23・24のノートの配置、Properties、Note時刻、Undo／Redo、保存・別起動を受入。赤いカーソルとステータスのOffsetは原版と差が残る。原版はC5の図で `-00:00.416`、B4の図で `00:00.000`。Macは挿入直後にそれぞれ `00:00:00.000` と `00:00:08.500`。音符選択時のPropertiesのタブ数と位置にも差がある。範囲外のノートの発音、Windows原版での読込は未検証。図25・26の白い範囲からのInsertはUIF-03-34で扱う。
