# UIF-06-08 Segment1へのPattern Track追加

## 原版と入力

O。DirectMusic Producer 5.3.0.900の図03・06・07を個別に目視した。追加前のSegment1にはTempo、TimeSig、Chordmap、Signposts、Chords、3つのSequence Part、Bandsがある。TimeSigヘッダーの右クリックから開くAdd New Tracksで、Pattern TrackはParameter Control TrackとScript Trackの間にある。確定後のグループ1のPatternはChordとSequenceの間に折りたたまれた1行で、ヘッダーは `1: 1 (1): Pattern`、右端は四角ボタン。TimeSigの選択色と既存の行を保ち、Chord見出しに `(M)` が付く。[図03](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-03-segment1.jpg) · [図06](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-06-select-pattern.jpg) · [図07](../../legacy/windows/docs/analysis/original-gui/figures/pattern-style-pat-07-inserted-pattern.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md#原版で観測した-pattern-track)

L・I。原版の凍結Project2はMacの作業ツリーで取得できなかった。原版記録の参照関係をもとに、Chordmap1、Signpostの `^F`、第2小節第2拍のDbM、PChannel 1／2／10のSequence、Band0、120.00→96.50 BPM、4/4→6/8を持つ合成Project2を作成した。Sequenceは各1音の目印を置いた。子窓を最大化し、初期に展開されるSequence Part 1を手動で折りたたんで比較した。[和声素材の原版記録](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md) · [入力生成](../../local/evidence/ui-fidelity/UIF-06-08/fixture.cpp)

## macOS Release版の修正と操作

L・I。既存のAdd New Tracksで選択順と確定経路は成立していた。修正前のタイムラインには橙色のPattern帯があり、右端の展開ボタンとChord見出しの `(M)` が欠けていた。折りたたみを既定にし、グループ・PChannel・Part名、灰色の行、Pattern Partの拍とGrid、右端の四角ボタンを表示するよう変更した。Patternとグループを共有するChordに `(M)` を表示する。先行版のダブルクリックによる子エディターへの入口も別起動で確認した。[修正前の選択](../../local/evidence/ui-fidelity/UIF-06-08/baseline-selected.jpg) · [修正前の追加直後](../../local/evidence/ui-fidelity/UIF-06-08/baseline-added.jpg) · [1280 ptの追加直後](../../local/evidence/ui-fidelity/UIF-06-08/wide-final-added.jpg) · [900 ptの追加直後](../../local/evidence/ui-fidelity/UIF-06-08/narrow-added.jpg)

L。両幅でTimeSigヘッダーからAdd Track(s)...を開いた。1280 ptは選択後のEscと矢印＋Return、900 ptはCancelとOKを確認した。取消しとUndoでPattern行が消え、Redoで折りたたまれた行が戻った。四角ボタンは同じタイムライン内にピアノロールを開き、既存のSequenceを下へ送る。1280 ptでは展開中に確認用の1音を挿入し、ドラッグでGrid 2から4へ移動した。途中の保存から長さ192 ticks、Variation mask `0xffffffff`、音高の変更を独立に確認し、Backspaceで削除した。[操作記録](../../local/evidence/ui-fidelity/UIF-06-08/accessibility.json) · [900 ptの展開](../../local/evidence/ui-fidelity/UIF-06-08/narrow-expanded.jpg) · [タイムラインの実装](../../apps/desktop/src/editors/Timeline.cpp)

## 保存と別起動

O・L・I。原版の後続記録にあるPattern名・16小節・Reset Variation Order on Playオフ・PartのChord/Scaleを、新規追加時の初期値に適用した。MacではPartの長さもPatternと同じ16小節にした。両幅の保存SGPでグループ1の `DMTK > DMPT` が1件だけ増え、Pattern／Partは各1件、Part参照は同じGUIDでPChannel 1、拍子は4/4、初期状態に戻したノートは0件だった。既存9トラックとSGPの残りのチャンクは全バイト一致。PROの差はSegment1参照のサイズと時刻だけで、GUID・参照名と他のファイルを保持した。各コピーを別プロセスで起動し、折りたたまれたPatternと3つのSequenceを確認した。Release CTestは145件成功。[原版の設定と保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md#原版で観測した-pattern-track) · [初期値の実装](../../apps/desktop/src/editors/SegmentCreation.cpp) · [独立検証](../../local/evidence/ui-fidelity/UIF-06-08/verification.json) · [検証手順](../../local/evidence/ui-fidelity/UIF-06-08/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-08/ctest-release.log)

UIF-06-08を修正して受入。原版の前後3枚を目視した。MacではChordセル名の省略、行の高さと字形、上部のSequence操作欄に表示差が残る。原版ファイルとの全バイト比較、原版での追加操作の追試、`(M)` に対応するKeep Constantの演奏比較は未検証。次はUIF-06-09で展開したPatternの外観とヘッダーのメニューを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
