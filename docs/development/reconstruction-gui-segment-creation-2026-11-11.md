# GUI-02 新規Segmentとトラック追加

2026-11-11 JST。原版SEG-01とMac Releaseの比較をもとに、空ProjectからのSegment作成を変更した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-01-creation.md) · [変更前のMac画面と観測](reconstruction-gui-baseline-2026-11-11.md) · [照合工程](../plans/original-gui-fidelity-plan.md)

## 作成と追加

- New FilesでSegmentを確定すると、4/4・4グリッド・20小節のSegmentが開き、Segment Lengthが表示される。Lengthを取り消すと20小節のままAdd New Tracksに進む。追加を取り消すとTimeSigだけが残る。作成したSegmentを次回のPrimaryに選ぶ。演奏中は進行中の再生を維持する。[作成経路](../../apps/desktop/src/Main.cpp) · [空Segmentの生成](../../modules/formats/src/directmusic.cpp)
- Segment LengthのNumber MeasuresとClocktimeで入力欄と換算を切り替える。Clocktimeでは120 BPM・4/4でtickを切り上げ、正確な指定時間を100 ns単位で `segh` に保持する。この保存方式はWindows再構築側の実装と形式を根拠とした。原版でClocktimeの値を確定した場合の保存結果は未観測。Macの現行演奏はtickの長さを使い、テンポ変更後の固定時刻での終端はGUI-04に残る。Propertiesで長さを別のtick値へ明示的に変更すると、時間指定からtick指定に変える。[保存処理](../../modules/formats/src/segment_edit.cpp) · [Windows側の長さ計算](../../legacy/windows/src/producer/segment_structure.cpp)
- Add New Tracksは原版の順序で17種を表示し、Bandを初期選択する。選択したトラックは1回のUndo／Redoでまとめて変更される。Bandは空のBands行で始まる。既存SegmentからはEditまたはTimelineのメニュー、Macの⌘⇧T、Insertキーのある環境ではCtrl+Insertで開く。内蔵Pattern Trackの行は未対応として表示する。Wave Trackには既存のWave形式・Part編集を使う。[長さと追加ダイアログ](../../apps/desktop/src/editors/SegmentCreation.cpp) · [Timelineの表示](../../apps/desktop/src/editors/Timeline.cpp)
- DemoやSMF取込に使う既存のSegment生成経路は、従来のトラック構成とインデックスを保つ。Segmentの中に存在しないTempo、TimeSig、Sequence、BandsはTimelineに出さない。Sequenceを追加するとピアノロールが現れる。

## Mac Releaseでの確認

空の検証Projectを `--open` で開き、Release版の通常のNew Filesから3文書を作った。アプリのSave Projectで保存し、独立したPythonのRIFF読み取りで検証した。出力と実行ログは `local/evidence/original-gui-baseline/` に記録した。

| 文書 | Release操作 | `segh` とトラックの照合 |
| --- | --- | --- |
| Segment1 | Lengthで20小節・0:40.000。Clocktimeに切り替えてCancel。BandとChordをShift+↓で選択してCancel | 61,440 ticks。4/4・4グリッドのTIMSだけ。画面でもピアノロールがなく、Time Sigと4/4が表示された |
| Segment2 | 21小節・0:42.000を確定し、既定のBandを追加 | 64,512 ticks。TIMS、空のDMBT。新規作成後のTransportはSegment2 |
| Segment3 | Clocktimeを0:03.751に変更し、BandとChordを確定。Undoで保存し、Redo後に再保存 | 5,762 ticks、37,510,000 × 100 ns、長さフラグ1。UndoでTIMSだけ、RedoでTIMS・空のDMBT・cord |

Segment1ではEditのAdd Track(s)からSequenceを追加し、ピアノロールを確認した。UndoでTimeSigのみの保存状態に戻った。別のReleaseプロセスで3文書を再読込し、Segment1の61,440 ticksとSegment3の5,762 ticksを画面で確認した。最終Releaseで⌘⇧Tから一覧を開き、Pattern Trackが選択に残らないことも確認した。 `creation-proof/` にProject、子文書、`undo.json`、`redo.json`、起動時の `reopened.png` を保存した。

Debug・ReleaseのCTest各125件、core ASan／UBSanのCTest 124件が成功した。SMFの取込・書き出し、従来のSegment生成、Clocktimeの保存と明示的なtick編集の回帰を含む。

## 残る照合

GUI-02は継続中。次はViewの通常表示・全表示と保存、Treeのファイル／論理ノード、MDIと浮動Propertiesの対象・フォーカス、再起動時の復元。New Filesの複数ファイル種別、Extension barsとpick-upの挙動、Sequence追加直後の折りたたみ、原版と同じ配置・見た目も残る。Clocktimeの厳密な再生終端はGUI-04で扱う。新たなWindows実行や音響録音は行っていない。
