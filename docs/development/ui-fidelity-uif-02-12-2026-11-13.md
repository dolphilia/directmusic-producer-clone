# UIF-02-12 Add New Tracksの一覧

## 原版の根拠と受入条件

- O。原版5.3.0.900、96 DPI。Lengthを取り消すと`Segment1 - Add New Tracks`が開く。310×294 pxのダイアログで左に17項目、右にOKとCancelが縦に並ぶ。Bandが青い初期選択。Shift+下矢印でBandとChordが選択され、Cancel後のTimelineには4/4のTimeSigだけが残った。[初期と複数選択](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md#3-add-new-tracks-の選択と取り消し)
- O。既存のSegmentからAdd Track(s)を開き直すとBandが初期選択。修飾なしでSequenceをクリックしOKを押すと、TimeSigの下に折りたたまれたSequenceが1本追加された。保存後は61440 ticks、TIMSと`seqt`。[Sequenceの追加と保存](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md#4-既存の-segment-へ-sequence-track-を追加する)
- L。変更前のReleaseでは20 ptの行が縦に並び、OK／Cancelは下段に横並び。Bandの初期選択とShift+下矢印の範囲選択は動作した。リストにフォーカスした状態でReturnを押すとダイアログが開いたままだった。[変更前](../../local/evidence/ui-fidelity/UIF-02-12/before-range.jpg)

1. 原版と同程度の寸法・行高で17項目を並べる。Bandの初期選択、Shift+下矢印での2行選択、Cancel後に初期TimeSigだけが残ることを確認する。
2. 既存Segmentから開き直し、Sequenceの単独選択をOKで確定。折りたたまれた1行、Undo／Redo、保存と別プロセスでの復元を確認する。
3. 一覧のフォーカス、ボタンへのTab、Return／Escと、複数選択が実際に追加へつながることをReleaseで確認する。確定・取消しのキーに原版観測がなければMac側の判断として記録する。

## 実装とReleaseでの結果

macOS 15.6.1、Retina 2倍。空の合成ProjectからSegment1を作成し、Segment LengthをEscで閉じて比較した。新しい一覧はダイアログ全体が310×294 pt、一覧が175×246 pt、行高12 pt。OKとCancelは各88×21 ptで右列に置いた。JUCEのListBoxで行名と選択状態を公開し、内枠、青い選択、点線のフォーカスを描画した。OK／CancelにはSegment Lengthと共通のボタンを使う。[原版とMacの比較](../../local/evidence/ui-fidelity/UIF-02-12/track-list-comparison.png) · [実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [初期素材のSHA-256](../../local/evidence/ui-fidelity/UIF-02-12/inputs.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 初期選択とCancel | 原版と同じ17項目が一度に見え、Bandが選択された。Shift+下矢印でBandとChordを選択。Cancelで閉じると4/4のTimeSigだけが残り、Transportの対象はSegment1だった。[2行選択](../../local/evidence/ui-fidelity/UIF-02-12/band-chord-selected.jpg) · [Cancel後](../../local/evidence/ui-fidelity/UIF-02-12/cancelled-tims.jpg) |
| Sequenceの確定 | 既存SegmentのAdd Track(s)をMacのCommand+Shift+Tで開き直すとBandが選択された。修飾なしでSequenceをクリックし、OKで確定。TimeSigの下に折りたたまれた1行が増えた。Undoで消え、Redoで同じ表示に戻った。[Sequence選択](../../local/evidence/ui-fidelity/UIF-02-12/sequence-selected.jpg) · [追加後](../../local/evidence/ui-fidelity/UIF-02-12/sequence-added.jpg) · [Redo後](../../local/evidence/ui-fidelity/UIF-02-12/redo-sequence.jpg) |
| フォーカスと空選択 | Tabで一覧 → OK → Cancel、Shift+Tabで一覧へ戻った。本体幅900 ptでも全17項目が見える。CommandクリックでBandの選択を解除するとOKが無効になり、Returnでも開いたまま。Escで閉じて既存のSequenceを保持した。[900 ptの本体](../../local/evidence/ui-fidelity/UIF-02-12/narrow-main.jpg) · [一覧](../../local/evidence/ui-fidelity/UIF-02-12/narrow-track-list.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-02-12/accessibility.json) |
| 複数の確定 | 別の新規Segment2でShift+下矢印からReturnを押すと、TimeSigに加えて空のChordsとBandsが表示された。保存・別起動して両方を確認した。[追加後](../../local/evidence/ui-fidelity/UIF-02-12/multi-added.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-02-12/reopened-multi.jpg) |
| 別プロセス | 同じProjectと表示設定を読み直すと、Segment1が折りたたまれたSequenceで開いた。開閉ボタンで展開して再び折りたたみ、TreeからSegment2も開いた。[復元直後](../../local/evidence/ui-fidelity/UIF-02-12/reopened-sequence.jpg) · [展開後](../../local/evidence/ui-fidelity/UIF-02-12/reopened-expanded.jpg) |

### 保存値と再演奏

RIFFを独立に読んだ結果、Cancel後は`TIMS`、Sequence確定後は同じ`TIMS`と空の`seqt`だけだった。両方とも61440 ticks、開始0、4/4・4グリッド。既存のTimeSigとトラック一覧以外のチャンクは全バイト一致し、UndoとRedoでそれぞれのファイル全体が一致した。Segment2は`TIMS`、空の`DMBT`、空の`cord`。Projectには両方のファイル名が保存され、別起動後も3ファイルは同一だった。[独立検査](../../local/evidence/ui-fidelity/UIF-02-12/verification.json) · [検査コード](../../local/evidence/ui-fidelity/UIF-02-12/verify.py)

別起動したSegment1を先頭から再生した。48 kHzのCore Audio callbackで再生開始から3.669秒の時点に再生中かつ非ゼロフレーム0件を確認した。空トラックの確認として実施し、WAV収録・実音の聴取は未実施。[callbackの記録](../../local/evidence/ui-fidelity/UIF-02-12/reopen-monitor-playing.json)

### 受入と残差

一覧の順序・行高と配置、Bandの初期選択、範囲選択とCancel、Sequenceだけの確定・Undo／Redo・保存・別起動を受入。ReleaseビルドとCTest 144件が成功し、ZIP内の実行ファイルは検証候補と一致した。[ビルドログ](../../local/evidence/ui-fidelity/UIF-02-12/build-release.log) · [CTest](../../local/evidence/ui-fidelity/UIF-02-12/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-02-12/release-archive.sha256)

macOSのウィンドウ枠とフォントを使うため、タイトルと文字の形に差がある。Tab順、Return／Esc、Commandクリックによる空選択とOKの無効化はMacで採用した操作。原版のCtrl+Spaceでは選択が残った記録があり、空選択と複数トラックの確定は未観測。表示設定のない既存Sequence文書の初回自動展開は従来どおりで、今回の折りたたみは開いているTimelineへの追加時に適用する。原版のヘッダー幅と開閉ボタンの配置はTimelineの照合へ引き継ぐ。

## SEG-01の図版確認（12/12）

[原版資料](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md)を通読し、本文掲載の12点を目視した。元の図番号で状態を記録する。[図11〜19](../../local/evidence/ui-fidelity/UIF-02-12/original-contact-1.jpg) · [図20〜38](../../local/evidence/ui-fidelity/UIF-02-12/original-contact-7.jpg)

| 図 | 目視した状態 |
| --- | --- |
| 11 | Project2だけがTreeにあり、右の作業領域は空。 |
| 13 | Create New File(s)の一覧でSegmentを選択。Use Default Namesがオンで名前欄が無効。 |
| 14 | 背後にSegment1。Lengthの初期値20小節、40秒換算。 |
| 15 | Clocktimeを選択し、Measuresが無効、分・秒・ミリ秒が有効。 |
| 16 | Lengthの取消し後のAdd New Tracks。Bandが初期選択。 |
| 19 | BandとChordの2行を選択。 |
| 20 | Cancel後のTimeSig 4/4のみのTimeline。 |
| 22 | TimeSigの右クリックメニュー。Add Track(s)と選択ストリップの時間領域。 |
| 24 | 開き直したAdd New TracksでSequenceだけを選択。 |
| 25 | TimeSigの下に折りたたまれたSequence。 |
| 36 | Segment2で21小節に増加。換算42秒。 |
| 38 | 21小節のSegment2に空のBands。Treeに2つのSegment。 |
