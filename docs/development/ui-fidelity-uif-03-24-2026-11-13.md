# UIF-03-24 Tempoの空拍と96.50の挿入

## 原版の根拠と受入条件

- O。第2小節の第3拍を右クリックすると、Tempo行が淡黄色、対象の1拍が黒。InsertとPropertiesが有効で、DeleteとCycle Temposは灰色。Tempo Propertiesは `None` を表示し、Measure・Beat・Tickの空欄と各スピンは無効。[空拍メニュー](../../legacy/windows/docs/analysis/original-gui/figures/timed-09-tempo-empty-menu.jpg) · [空拍Properties](../../legacy/windows/docs/analysis/original-gui/figures/timed-10-tempo-empty-properties.jpg)
- O。InsertでTempo Propertiesが開き、`120.00`・`2`・`3`・`0` が入る。Tempo欄に `96.50` を入力してTabで確定し、閉じると黒い拍に白い `96.50` が出る。Transportも `96.50` で、赤いカーソル線は拍頭から約6 px右に残る。調査時のSGPの記録は4608 clocks、96.50 BPM。[Insert直後](../../legacy/windows/docs/analysis/original-gui/figures/timed-12-insert-tempo.jpg) · [96.50の確定後](../../legacy/windows/docs/analysis/original-gui/figures/timed-18-tempo-9650.jpg) · [原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md)
- L。変更前も空拍を選び、Insertの初期値をTabで96.50に更新できた。Propertiesの空欄は白く、無効なスピンは消えていた。メニューにはInsert、Delete、Cycle Tempos、Add Track(s)、Propertiesがあり、クリックした位置から拍頭へカーソルが移った。[変更前のメニュー](../../local/evidence/ui-fidelity/UIF-03-24/before-menu.jpg) · [変更前の空欄](../../local/evidence/ui-fidelity/UIF-03-24/before-empty.jpg) · [変更前の確定後](../../local/evidence/ui-fidelity/UIF-03-24/before-final.jpg)

1. 通常幅と狭幅で空拍を選び、メニューの有効状態、Propertiesの無効欄と、閉じた時の未編集状態を照合する。
2. Insertで既定値を確認し、Tabで96.50を確定する。1拍の選択、赤いカーソル、Transportと保存値を比べる。
3. 挿入と値変更の履歴をそれぞれ戻して再適用する。別起動で復元し、SMFとWAVの時刻を照合する。

## 実装と照合

Tempoのメニューを217 pt幅にし、原版の項目順と区切りを反映した。Tempo Propertiesには既存の角形タブと凹型の枠を使い、4行を21 pt間隔、欄とスピンを計58×16 ptに配置した。空拍では `None` と3つの空欄が灰色になり、無効な上下スピンも表示する。選択と挿入の単位は1拍で、赤いカーソルとTransportの参照位置はクリック位置を保持する。Tempoの時刻を編集した場合は、カーソルも変更後のイベント位置へ移る。[メニュー比較](../../local/evidence/ui-fidelity/UIF-03-24/menu-comparison.png) · [空拍Properties比較](../../local/evidence/ui-fidelity/UIF-03-24/empty-comparison.png) · [Insert直後の比較](../../local/evidence/ui-fidelity/UIF-03-24/insert-comparison.png)

UIF-03-23の120.00を追加済みのSegmentを使い、macOS 15.6.1、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、停止中、150 pt／小節で照合した。両幅で第2小節の第3拍を右クリックし、淡黄色の行と黒い1拍、Insert／Propertiesの有効とDelete／Cycle Temposの無効を確認した。通常幅では右クリックから、狭幅ではメニューをEscで閉じてF11からPropertiesを開いた。空欄を閉じても文書は未編集のまま。両幅でメニューのInsertを選び、120.00・2／3／0を確認した。通常幅では貼り付け、狭幅では数値キーで96.50を入力し、TabでMeasureへ進んだ後に閉じると、黒い1拍の白い値とTransportに96.50が出た。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-24/prepare.py) · [原版と変更前後の行表示](../../local/evidence/ui-fidelity/UIF-03-24/tempo-comparison.png) · [通常幅の確定後](../../local/evidence/ui-fidelity/UIF-03-24/main-final.jpg) · [狭幅の確定後](../../local/evidence/ui-fidelity/UIF-03-24/narrow-final.jpg)

両幅のSGPは全バイト一致した。変更は `tetr` に追加した16バイトのイベントのみで、0 ticksの120.00と4608 ticksの96.50、既存のTimeSig・音符・CCを検査した。通常幅で値変更をUndoしたSGPは120.00の挿入直後と一致し、両幅でさらに挿入をUndoしたSGPは入力に一致した。Redo後も両幅で96.50の保存直後に一致。別プロセスで前回のProjectを読み直し、TreeからSegment1を開くとTransportに96.50が戻った。F11で96.50・2／3／0を確認した。[保存SGP](../../local/evidence/ui-fidelity/UIF-03-24/main-final.sgp) · [値変更のUndo](../../local/evidence/ui-fidelity/UIF-03-24/main-undo-value.jpg) · [挿入のUndo](../../local/evidence/ui-fidelity/UIF-03-24/main-undo-insert.jpg) · [別起動のProperties](../../local/evidence/ui-fidelity/UIF-03-24/reopen-properties-panel.png)

別起動のSMFは4608 ticksに621,762 µs／四分音符を記録した。音符・PBend・ExpressionのトラックはUIF-03-23のSMFと全バイト一致。先頭2小節の48 kHz WAVは、変更点に達する144,000フレームまで追加前と同一で、全長は192,000→203,689フレーム。第3拍だけを書き出した29,845フレームのPCMは全体の対応区間と一致した。ReleaseビルドとCTest 144件が成功。候補ZIPを検査し、実行ファイルの一致を確認した。[SMF](../../local/evidence/ui-fidelity/UIF-03-24/main/Segment1.mid) · [先頭2小節のWAV](../../local/evidence/ui-fidelity/UIF-03-24/edited.wav) · [第3拍のWAV](../../local/evidence/ui-fidelity/UIF-03-24/edited-beat.wav) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-24/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-24/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-24/release-archive.sha256)

## 受入と残差

空拍メニューからの挿入、無効欄、Tabでの値の確定、選択とカーソル、保存・履歴・別起動を受入。図18のOffsetは3.099秒、Macは3.100秒。原版で有効な `Select All` と `Delete Track(s)` は対象範囲を調べる必要があり、Macでは無効。狭幅のメニューはマウスでInsertを実行した。Returnでのメニュー確定は今回の操作では成立せず、F11と数値キー・Tabは確認した。Transportテンポ欄のスピンは前ケースからの残差。Core Audio callbackと実音の録音・聴取は今回未検証。[アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-24/accessibility.json)
