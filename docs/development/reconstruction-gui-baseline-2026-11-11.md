# GUI-01 Mac Releaseの比較基準

2026-11-11 JST。Windows側の基準はコミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` の原版 DirectMusic Producer 5.3.0.900 の操作記録。撮影環境は Windows 11、1280×800、96 DPI。SEG-01の参照画像は946×536、ほかの表の参照画像は1280×752。Mac側は Apple Silicon、macOS 15.6.1、C++20・JUCE 9.0.5の `macos-release`。ウィンドウの内容領域は1280×800論理pt、ネイティブ表示はRetina 2×。保存PNGはJUCEの内容領域を1×で取得し、OSのタイトルバーと別窓のメニューは含まない。[原版観測の来歴](../../legacy/windows/docs/analysis/original-gui/README.md) · [照合工程](../plans/original-gui-fidelity-plan.md)

## 対応と差

MacのPNGは `local/evidence/original-gui-baseline/screens/` 以下に保存した。

| 原版の操作記録と参照画像 | Macの操作と観測 | 残る作業 |
| --- | --- | --- |
| SEG-01。空ProjectからSegmentを作成し、LengthとAdd New Tracksを取り消す。[空Project](../../legacy/windows/docs/analysis/original-gui/figures/seg-01-11-project-created.jpg) · [TimeSigだけの初期状態](../../legacy/windows/docs/analysis/original-gui/figures/seg-01-20-initial-segment.jpg) | ⌘⇧Nと既定名で `Project1` を作成するとツリーにProjectだけが出る（`01.png`）。⌘NからSegmentを作ると、長さの確認なしで16小節・49,152 ticksの `Segment1` が開き、Tempo、4/4、SequenceとBandsが見える（`02.png`）。 | GUI-02。20小節・61,440 ticks、Length、複数トラック、取消し後のTimeSigだけの画面を再現する。 |
| SEG-06／08。Partを展開してPBendとExpressionを同時に表示する。[Partの記録](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md) · [同時表示](../../legacy/windows/docs/analysis/original-gui/figures/cc-36-expression-lane.jpg) | 2つのSequence PartとPChannel 1〜3を含む合成Segmentを開いた。Part 1ではPChannel 1と2の音符が見える。コントローラーを選ぶと同じ場所にExpression（`project/02.png`）、Pitch Bend（`project/03.png`）が切り替わる。 | GUI-03。Partと複数CCレーンを独立に開閉・選択し、曲線のResetを操作する。 |
| SEG-02／10。2文書の編集窓を開き、ツリーで別Segmentを選ぶと浮動PropertiesとTransportの対象が切り替わる。[文書切替](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md) · [ツリーで別対象を選択](../../legacy/windows/docs/analysis/original-gui/figures/props-23-tree-target-segment2.jpg) | 合成Projectを開くと最初のSegmentだけが開く（`project/01.png`）。ツリーのSegment2をダブルクリックすると2窓になり、ドックしたPropertiesにはSegment2の64,512 ticksが出る。Transportの選択とステータスはSegment1を保つ（`project/04.png`）。 | GUI-02。編集窓、Tree、Properties、次回演奏の対象を原版の観測に沿って連動させる。再生中の対象と作業中の対象の区別、浮動パネル、ウィンドウ復元を検証する。 |
| SEG-11／12。Repeat 1で折り返し、Elapsedは進んだままOffsetが戻る。[折り返し直後](../../legacy/windows/docs/analysis/original-gui/figures/loop-repeat-one-08.jpg) · [Music TimeとClock Time](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md) | Segment1のLoopで2:1:0〜3:3:0、Repeat 1を確認しPlay From Start。右のLoopと下のPlaying／小節:拍:tickを採取（`project/05.png`、`project/06.png`）。1回折り返し、21:1:0で自然終了（`project/07.png`）。下記にcallbackの結果を記す。 | GUI-04。Elapsed／Offset、Play Cursorの表示切替と追従、Clock Time・境界停止と保存を照合する。 |
| UI-01。通常の2段と全ツールバー表示。[通常](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-19-compact-segment.jpg) · [全表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) | 同じSegmentで固定の3段ツールバー、Tree・Properties・Statusのある既定表示（`project/07.png`）と、Propertiesを隠した表示（`project/08.png`）を比較。停止位置21:1:0と選択中のPartを保持した。Viewで個々のツールバーを選ぶ項目は現行版にない。 | GUI-02／04。Viewのチェック、通常・全表示、表示変更に対するTimelineの位置・選択の回帰を確認する。 |

## 入力・採取の再現

- 空Projectのケースはアプリ上で作成した。2文書のケースは `local/evidence/original-gui-baseline/fixture.cpp` で生成した。Segment1は20小節、4/4・120 BPM、Sequence 2本、PBendとExpression、Music Time 3,072〜7,680 ticks・Repeat 1。Segment2は21小節で音符を1個持つ。原版の画面の状態を照合するための合成データで、原版のバイナリ・音符列とは異なる。
- `cmake --build --preset macos-release` で、既存の `--snapshot` と同じ描画関数を呼ぶ採取用フックをローカルで一時的に加えた。差分の再現用に `local/evidence/original-gui-baseline/Main.before.cpp` と `Main.capture.cpp` を保管した。製品ソースからフックは取り除いた。採取版に `--baseline-captures <出力先>` を渡し、画面の操作後に出力先に `capture.request` を置くと次のPNGを生成する。2文書のケースは `--open <Mac GUI Baseline.pro>` で開始し、ツリーとTransportを手動操作した。
- `--monitor-probe` のCore Audio出力はMacBook Proのスピーカー、48,000 Hz、512 frames。再生中のピークは0.141486。 `loop.jsonl` の200 ms周期の記録で1回の後退（7,504 → 3,224 ticks）、`finished.json` で自然終了（61,440 ticks、再生フラグfalse）を確認した。callbackと画面の証拠であり、音響録音・聴取の検証は未実施。
- 根拠は原版の操作記録（O）と、このMac Releaseの挙動（L）。新たなWindows実行は行っていない。原版の画面と一致する操作がないケースは表の対応するMac画面を比較に用いた。
