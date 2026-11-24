# UIF-03-32 Display pick-up barと本体の境界

## 原版の根拠と比較条件

図19は追加2のSequence Partでピックアップを有効にした画面。第1小節の開始線が左端から約96 px右へ移り、その手前には無番号の領域とSequenceの拍線が出る。図22では展開したピアノロールの前1小節と後2小節が灰色で、ルーラー・TimeSig・Markerの格子は本体4小節だけ。図20はStart Barへ0を入力してTabで1に戻った状態、図21はRepeat 1で全長に戻したLoopの1:1:1:0〜5:1:1:0。原版の保存解析では音楽長12288 ticks、Start 0、Loop 0〜12288。今回の受入はこれらの表示と操作、空Partでの保存・別起動まで。[原版の本文と保存解析](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#sequence-track-の有無で変わる保存と表示) · [図19](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-19-pickup-and-extension.jpg) · [図20](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-20-segment-start-lower.jpg) · [図21](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-21-loop-range.jpg) · [図22](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-22-expanded-piano-roll.jpg)

UIF-03-31の保存から4/4・4分割、空のMarker TrackとPChannel 1の空Sequence Partを含む4小節の素材を複製した。Sequenceの追加は2、ピックアップは0。macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、停止中、96 pt／小節。修正前はSegment Lengthのピックアップ欄が無効だった。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-32/prepare.py) · [修正前のLength](../../local/evidence/ui-fidelity/UIF-03-32/before-length.jpg)

## 実装と照合

Segment LengthとPartのChangeから、ピックアップの変更だけを確定できるようにした。読み込みは従来の `qExB` 第1版とピックアップ値を加えた第2版を扱う。単一PChannel 1の既存 `psqc` はオフセット48を使い、他のデータを保持する。Timelineの左端をパートのピックアップ開始まで広げ、通常のルーラーとTiming・Markerの拍線はtick 0から描く。Sequenceのグリッドはパートの前後の範囲を描き、展開中は前後を灰色にする。Start Barの下向きスピンと0の入力は1に補正する。Loop Resetは既存の本体長に基づく処理で照合した。[形式の実装](../../modules/formats/src/segment_edit.cpp) · [Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp) · [既存形式と保存の回帰検査](../../tests/segment_edit_tests.cpp)

両幅でピックアップを確定すると第1小節の開始線はx=542からx=734へ移動した。192実ピクセル＝96 pt。第4小節の終端はx=1502、Sequenceの終端はx=1886で、右の追加2小節分は192 pt。ピックアップ区間のルーラー・TimeSig・Markerには番号や拍線が出ず、展開したピアノロールでは前後が灰色になった。900 ptでは右側の溝を押すと左端が−3072から−1120 ticksへ移り、右の残りが見えた。左側の溝で−3072へ復帰した。同じ幅でEscによる取消しとReturnによる確定も照合した。[折りたたみの比較](../../local/evidence/ui-fidelity/UIF-03-32/timeline-comparison.png) · [展開の比較](../../local/evidence/ui-fidelity/UIF-03-32/piano-roll-comparison.png) · [狭幅の右端](../../local/evidence/ui-fidelity/UIF-03-32/narrow-right.jpg)

通常幅でStart Bar 1の下向きスピンを押し、続けて0を入力してTabで1に戻ることを確認した。狭幅でも0からTabで1。通常幅ではRepeat 1にしてLoop Endを一度Bar 4へ下げ、Reset Loop to Entire Segmentで1:1:1:0〜5:1:1:0へ戻した。別プロセスでLengthのピックアップオン、Partの1 Pickup Bar・2 Extension Bars、Start、Loop、展開した格子を復元。無変更OK後の再保存SGPは両幅で全バイト一致し、更新箇所はピックアップの設計情報とRepeat 1・Loop Endを保存したヘッダーだけだった。前ケースと同じ本体範囲の48 kHz WAVは全バイト一致した。Releaseのビルド、CTest 144件、候補ZIPの展開検査と実行ファイルの一致を確認した。[Startの補正後](../../local/evidence/ui-fidelity/UIF-03-32/main-start-tab.jpg) · [Loopの比較](../../local/evidence/ui-fidelity/UIF-03-32/loop-comparison.png) · [別起動のPart](../../local/evidence/ui-fidelity/UIF-03-32/reopen-part.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-32/accessibility.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-32/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-32/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-32/release-archive.sha256)

## 受入と残差

図19〜22の空Partで、ピックアップ1・追加2、本体Start・Loop、保存と別起動を受入。鍵盤の表示密度、Markerの地色、Start・Loopのスピン外観には原版との差が残る。Macで作成した第2版の設計チャンクのWindows原版での読込は未検証。今回は空Partの範囲WAVまでを検証した。ピックアップと追加範囲へのノート入力、および発音は後続で照合する。
