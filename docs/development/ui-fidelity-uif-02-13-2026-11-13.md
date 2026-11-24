# UIF-02-13 Create New File(s)の種別一覧と既定名

## 原版の根拠と受入条件

- O。DirectMusic Producer 5.3.0.900の237×330 pxの独立画像。Project、Audiopath、Band、Chordmap、Container、DLS Collection、Script、Segment、Style、Toolgraph、Waveの順に11種が並ぶ。Ctrl+NでProjectが選択され、Use Default Namesはオン、Name欄は空で灰色。Segmentを選んでも既定名はオンのままで、クリックでチェックを外すとName欄が白くなった。Escで作業領域へ戻った。[予備観測](../../legacy/windows/docs/analysis/original-gui/pilot.md)
- O。別の96 DPIの作業用コピーで、Projectを確定するとNew Projectへ進んだ。作成済みProjectでSegmentを既定名のまま確定するとSegment1とSegment Lengthが開いた。[作成の確定](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md)
- L。変更前はSegmentが初期値のコンボと入力可能なName欄、Create／Cancel。Projectはこの一覧の外にある別のコマンドだった。[変更前](../../local/evidence/ui-fidelity/UIF-02-13/before-types.jpg)

1. 約237×330 ptで一覧の順序・寸法、Projectの初期選択、Name欄の無効と有効の状態を照合する。
2. 一覧のクリックと上下キー、既定名チェックのクリックとSpace、Tabによる無効欄の通過、Cancel／Esc後の文書の保持を確認する。
3. Projectの確定でNew Projectへ進むことと、Project内で既定名のSegmentを確定してSegment Lengthへ進むことを確認する。保存と別起動でSegmentの名前と初期値を確かめる。

## 実装とReleaseでの照合

macOS 15.6.1、Retina 2倍。独立した表示設定で空の作業領域から開始し、GUIで合成Projectを作成した。新しい窓は237×330 pt。File Typesの一覧はx15、y46 pt、202×173 ptで行高12 pt。Name欄はx15、y247 pt、202×20 pt。OK／Cancelは下段に88×21 ptで並ぶ。先行ケースの内枠、点線フォーカス、角形チェック、既定ボタンを共通の描画として使った。[比較画像](../../local/evidence/ui-fidelity/UIF-02-13/new-file-comparison.png) · [実装](../../apps/desktop/src/editors/NewFileDialog.cpp) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-02-13/inputs.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 初期状態と種別選択 | Command+Nとツールバーの両方でProjectが初期選択され、Use Default Namesがオン、Nameは空で無効。下・上矢印でAudiopathとProject、クリックでSegmentへ移動した。900 pt幅でも11種すべてが表示された。[初期状態](../../local/evidence/ui-fidelity/UIF-02-13/initial-project.jpg) · [900 ptの本体](../../local/evidence/ui-fidelity/UIF-02-13/narrow-workspace.jpg) · [一覧](../../local/evidence/ui-fidelity/UIF-02-13/narrow-segment.jpg) |
| チェックとName | 一覧からTabで無効のNameを飛ばしてチェックに移動。SpaceでオフにするとSegment選択を保ったままNameが白くなり、アクセシビリティ上も編集欄に切り替わった。Shift+TabでNameへ入り、文字列を入力してEscで取り消すと空の作業領域に戻った。クリックでも切り替わる。[Nameが有効な状態](../../local/evidence/ui-fidelity/UIF-02-13/segment-custom.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-02-13/accessibility.json) |
| Project | ProjectをReturnで確定すると既存のNew Projectが開き、名前の初期値はProject1。Creation Proofに変更して作成するとTreeにProjectだけが表示された。編集中のSegmentがある状態で再びProjectを確定すると保存確認が出て、Cancelで元のProjectとSegmentを保持した。[New Project](../../local/evidence/ui-fidelity/UIF-02-13/new-project-route.jpg) · [保存確認](../../local/evidence/ui-fidelity/UIF-02-13/project-dirty-guard.jpg) |
| Segmentと他の種別 | 既定名でSegmentをクリックとOKで確定し、Segment1のLengthが20小節・40秒で開いた。LengthのEsc後はAdd New Tracks、再度EscでTimeSigだけのSegmentへ進んだ。その後Chordmap1を作成し、次のSegmentはReturnでSegment2のLengthに進んだ。Scriptでは指定名を入力後にチェックを往復しても入力が残り、Name欄でReturnを押してNamed Scriptを作成できた。[Segment Length](../../local/evidence/ui-fidelity/UIF-02-13/segment1-length.jpg) · [Chordmap1](../../local/evidence/ui-fidelity/UIF-02-13/chordmap-created.jpg) · [指定名で作成](../../local/evidence/ui-fidelity/UIF-02-13/custom-script-created.jpg) |
| 保存と別プロセス | Creation Proof.proにSegment1、Chordmap1、Segment2、Named Scriptを保存。新規ダイアログのCancelで4文書が保持された。別起動で4文書がTreeに戻り、Segment2とNamed Scriptも開いた。[別起動のTree](../../local/evidence/ui-fidelity/UIF-02-13/reopened-project.jpg) · [Segment2](../../local/evidence/ui-fidelity/UIF-02-13/reopened-segment2.jpg) · [Named Script](../../local/evidence/ui-fidelity/UIF-02-13/reopened-script.jpg) |

両SegmentはRIFFの`segh`が61440 ticks・開始0、トラックは4/4の`TIMS`だけだった。Projectの4参照、ChordmapとScriptの内部名を独立に読み、保存した5ファイルのSHA-256が別起動後も一致した。Releaseの構成・ビルド・GUI起動とCTest 144件が成功し、ZIPの実行ファイルは検証候補と一致した。[保存値の検査](../../local/evidence/ui-fidelity/UIF-02-13/verification.json) · [検査コード](../../local/evidence/ui-fidelity/UIF-02-13/verify.py) · [ビルドログ](../../local/evidence/ui-fidelity/UIF-02-13/build-release.log) · [CTest](../../local/evidence/ui-fidelity/UIF-02-13/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-02-13/release-archive.sha256)

### 受入と残差

ファイル種別の一覧と初期選択、既定名の切替、取消し、ProjectとSegment Lengthへの遷移を受入。Macでは文書種別ごとに1から未使用の番号を探す。調査資料で確認できるSegment1／2とChordmap1に合わせた。原版の削除後の番号割当、複数種別の確定、指定名での確定時の原版挙動は未観測。

macOSのタイトル枠とフォントを使用する。原版の下線付きアクセスキーは今回の照合外。既定名オフでNameが空の間はMac側でOKを無効にした。Projectの確定先にはMacの既存New Projectを使い、Locationの指定は保存時に行う。今回の受入は作成・保存・復元を対象とし、音声試験は未実施。

## 予備観測の図版確認（6/6）

[予備観測の本文](../../legacy/windows/docs/analysis/original-gui/pilot.md)を通読し、掲載画像6点を確認した。

| 図版 | 目視した状態 |
| --- | --- |
| pilot-new-files-project | Projectの初期選択、既定名オンと無効なName。 |
| pilot-new-files-segment | Segmentの選択に移り、既定名とName欄は初期状態。 |
| pilot-new-files-custom-name | Segmentの選択を保ち、既定名を外すとName欄が白い。 |
| archive-segment-open | Tempo、TimeSig、折りたたまれたSequenceとBands。Sequenceの右端に開閉ボタン。 |
| archive-sequence-expanded | 鍵盤、ピアノロール、No CC TracksがSequenceの下に開き、Bandsが下へ移る。 |
| archive-note-properties | MIDI NoteとVelocity、Start Time／End Time／Durationの列。図版の下端は切れている。 |

後半3点は別の96 DPI観測から抽出された。TimelineとSequence Propertiesの照合で使用する。[原版の参考画像](../../local/evidence/ui-fidelity/UIF-02-13/original-sequence.jpg)
