# UIF-03-31 Sequence PartのExtension barsと保存

## 原版の根拠と比較条件

図16では、4小節のSegmentにPChannel 1のSequence Trackを追加すると、Sequence Track PropertiesのPartタブに `0 Pickup Bars` と `0 Extension Bars` が出る。図17はSegment LengthでExtension barsだけを2にした直後。ルーラー、TimeSig、Markerは第4小節の終端で止まり、Sequenceだけがx=657付近からx=849まで伸びる。折りたたみボタンは本体終端の手前にある。図18ではPartが `0 Pickup Bars` と `2 Extension Bars` を表示する。原版の保存値は本文の解析にある長さ12288 ticks、Start 0、`psqc` のオフセット44に追加2、48にピックアップ0を根拠とした。[原版の本文](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#sequence-track-の有無で変わる保存と表示) · [図16](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-16-sequence-part-initial.jpg) · [図17](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-17-sequence-extension.jpg) · [図18](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-18-sequence-extension-props.jpg)

UIF-03-30のTimeSig 4/4・4分割、空Marker、長さ4小節の入力を複製した。macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、停止中、96 pt／小節。修正前はSequenceを追加するとSegment LengthのExtension barsが無効になり、Sequence Track PropertiesにPartタブがなく、Sequenceの格子は画面右端まで続いた。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-31/prepare.py) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-03-31/before-track.jpg) · [修正前のLength](../../local/evidence/ui-fidelity/UIF-03-31/before-length.jpg)

## 実装と照合

Sequence Track PropertiesにTrack Group Assignment、Flags、Partのタブを用意した。PartにはName、PChannel、Extra Bars枠とChangeボタンを配置した。Segment LengthではExtension barsを確定したときだけ値を適用し、本体の長さと同じUndo履歴に載せる。空Partの0も扱い、追加数が同じ場合のOKは保存内容を変えない。Macで作成したTrackでは署名と版番号のある `qExB` にPChannel別の追加数を保存する。既存文書の単一PChannel 1・56バイト `psqc` では観測済みのオフセット44を読み書きし、ピックアップ値と未知データを保持する。形式テストでは空Partの追加2と再読込、追加0への復帰、既存 `psqc` の保全、不正な長さを同時に指定した場合の原子性を確認した。[形式の実装](../../modules/formats/src/segment_edit.cpp) · [PartとLengthの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [形式テスト](../../tests/segment_edit_tests.cpp)

両幅でAdd Track(s)から空のSequence Trackを加え、PChannel 1のPartに0・0が出ることを確認した。Treeの文書行からLengthを開き、1280 ptではOK、900 ptではReturnで追加2を確定。両幅と別プロセスでPartに0・2が表示され、Lengthは4 Measures・0:08:000。通常幅ではPartのChangeから9を入力してCancelし、Changeへフォーカスが戻って追加2を保持した。Undoで格子が4小節分へ戻り、Redoで6小節分に復帰。狭幅ではピアノロールを展開し、本体の後に灰色の2小節が出ることを確認した。[Partタブの比較](../../local/evidence/ui-fidelity/UIF-03-31/part-comparison.png) · [入力時のLength](../../local/evidence/ui-fidelity/UIF-03-31/main-length-two.jpg) · [狭幅での展開](../../local/evidence/ui-fidelity/UIF-03-31/narrow-expanded.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-31/accessibility.json)

両幅のルーラー、TimeSig、Markerはx=1310実ピクセルで終了。Sequenceだけはx=1502に次の小節線、x=1694に終端があり、追加範囲は384実ピクセル＝192 pt。ルーラーの番号は1〜4で、追加範囲の右は白。別プロセスで格子とPartの値を復元し、Lengthで無変更OKした後の再保存SGPは両幅の保存物と全バイト一致した。追加0から2への変更は `qExB` 1チャンクで、`segh` の12288 ticks・Start 0、TimeSigとMarker、空の `evtl`・`curl` が一致した。0〜12288 ticksを48 kHzで書き出したWAVも全バイト一致し、空Partに対応する384000フレームの無音を確認した。Releaseのビルド、CTest 144件、候補ZIPの展開検査と実行ファイルの照合が成功した。[原版とMacのTimeline比較](../../local/evidence/ui-fidelity/UIF-03-31/timeline-comparison.png) · [別起動のTimeline](../../local/evidence/ui-fidelity/UIF-03-31/reopen-grid-two.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-31/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-31/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-31/release-archive.sha256)

## 受入と残差

図16〜18の追加0→2、Sequenceだけの表示範囲、Undo／Redo、取消しと別起動を受入。Mac新規文書の `qExB` をWindows原版から読む試験は未実施。PartタブのNameとPChannelは表示用で、原版の色設定ボタン、PChannelのスピンと隣の欄には差が残る。ピックアップの確定・表示と追加範囲内のノート編集は後続で照合する。今回の音声検証は空PartのオフラインWAVまで。
