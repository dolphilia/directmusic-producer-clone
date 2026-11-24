# UIF-03-08 Sequenceの文書切替と編集履歴

## 原版の根拠と受入条件

- O。同じProject内のSegment1にMergeの履歴を作り、空のBandsを保存したSegment2.sgpをツリーからダブルクリックした。Add New TracksをCancelするとTimeSig 4/4の1行が表示され、Segment2.sgpは固定入力と全バイト一致した。[開くときのダイアログ](../../legacy/windows/docs/analysis/original-gui/figures/sel-54-open-segment2.jpg) · [取消し後](../../legacy/windows/docs/analysis/original-gui/figures/sel-55-second-document-cancel-add.jpg)
- O。Segment2ではEditのUndo／Redoが灰色。Editを閉じた直後のCtrl+Tabでは切替を確認できず、TimeSigの行をクリックしてからCtrl+Tabを押すとSegment1の4音と元の編集位置が再表示された。[Segment2のEdit](../../legacy/windows/docs/analysis/original-gui/figures/sel-56-segment2-edit-menu.jpg) · [Segment1に戻った画面](../../legacy/windows/docs/analysis/original-gui/figures/sel-60-ctrl-tab-with-focus.jpg) · [操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md#文書を切り替えたときの履歴)
- L。変更前のReleaseでは同構成のSegment2を開いてもAdd New Tracksが出ず、TimeSigとBandsの2行を表示した。EditのUndo／Redoは灰色でPasteは有効。TimeSigをクリックしてからCtrl+Tabを押すと、文書はSegment2のままでフォーカスが縦スクロールバーへ移った。[変更前のSegment2](../../local/evidence/ui-fidelity/UIF-03-08/before-two.jpg) · [変更前のEdit](../../local/evidence/ui-fidelity/UIF-03-08/before-two-edit.jpg)

1. 同じProjectの2文書を幅1280 ptと900 ptで開き、Segment1にMergeの履歴を作る。Segment2への切替とAdd New Tracksの取消し後に、Undo／Redoの灰色表示を確認する。
2. Editを閉じた直後とTimeSig行をクリックした状態のCtrl+Tabを別々に試す。Segment1に戻ると4音、カーソル、EditのUndoが復元されることを確認する。
3. Segment2でUndo／Redoを試し、元の文書とProjectをハッシュで確認する。Segment1側のUndo／Redoで2音→4音に戻し、保存値を前回の固定素材と照合する。

## 実装とReleaseでの照合

Ctrl+Tabで開いている子窓を開いた順に切り替え、Windowメニューと同じ処理で対象文書、ツリー、Transport、編集フォーカスを揃える。最小化中の子窓はキー切替で飛ばし、Windowから復元できる。EditのPasteはMergeかOverwriteが使えるときに有効にする。保存済みSegmentのTimelineをツリーから新たに開くとき、TimeSigと空のBandsだけの構成なら既存のAdd New Tracksを開く。TimeSigのみで初回に同じダイアログが開いた原版の別記録も判断に使った。[実装](../../apps/desktop/src/Main.cpp) · [TimeSigのみの原版記録](../../legacy/windows/docs/analysis/original-gui/seg-10-meter-clock.md)

macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt。UIF-03-07の2文書から、Segment1の2音入り入力と、Segment2のChord Trackを外したTimeSig 4/4・空Bandsの入力を用意した。子窓を最大化し、Segment1でC5とD5を9216 ticksへMergeした。続けてUndoとRedoを行い、原版の文書切替直前と同じく4音が青の状態から開始した。[合成手順](../../local/evidence/ui-fidelity/UIF-03-08/prepare.py) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-08/input.sha256)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| ツリーからSegment2を開く | 両幅でBand Trackを初期選択したAdd New Tracksが開いた。1280 ptではCancel、900 ptではEscで閉じた。ダイアログ表示中のCtrl+Tabで文書は切り替わらなかった。既に開いているSegment2へ戻ると、ダイアログは再表示されなかった。[初回の表示](../../local/evidence/ui-fidelity/UIF-03-08/main-add.jpg) · [Cancel後](../../local/evidence/ui-fidelity/UIF-03-08/main-two.jpg) |
| Segment2のEdit | 両幅でUndo、Redo、Pasteが灰色。TimeSigの2小節目をクリックしてからCtrl+ZとCtrl+Yを押しても、Segment2は3072 ticksのまま。1280 ptでSegment2を保存し、入力と全バイト一致した。[Edit](../../local/evidence/ui-fidelity/UIF-03-08/narrow-two-edit.jpg) · [キー入力後](../../local/evidence/ui-fidelity/UIF-03-08/main-two-ignored.jpg) |
| Segment1へ戻る | 1280 ptでEditをEscで閉じた直後のCtrl+Tabでも戻った。両幅でTimeSigにフォーカスを置いたCtrl+Tabでも戻り、青い4音、9216 ticks、Offset 00:00:06.000を確認。Segment2へ再度切り替えると3072 ticksを保持した。Segment1で右矢印を押すと、カーソルが9216から9408 ticksへ進んだ。[Esc直後の切替](../../local/evidence/ui-fidelity/UIF-03-08/main-after-escape-tab.jpg) · [TimeSigからの切替](../../local/evidence/ui-fidelity/UIF-03-08/narrow-focused-return.jpg) |
| 編集履歴を往復して確認 | Segment1へ戻ったときはUndo Insert SequenceとPasteが有効。Undoで青い2音に戻し、Segment2を挟んでもRedo Insert SequenceはSegment1だけで有効だった。1280 ptはEdit、900 ptはCtrl+Z／Ctrl+Yで操作。各幅でUndoの保存物は374 bytesの貼り付け前、Redoは414 bytesのMerge直後と全バイト一致した。[Segment1のUndo](../../local/evidence/ui-fidelity/UIF-03-08/main-one-edit.jpg) · [Segment2を挟んだ後のRedo](../../local/evidence/ui-fidelity/UIF-03-08/main-one-edit-redo.jpg) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-03-08/output.sha256) |
| 子窓が1つの場合と最小化中 | 1280 ptでSegment1だけのとき、Ctrl+Tabの前後で文書とカーソルを保持した。900 ptでSegment2を最小化するとCtrl+TabはSegment1を保持した。WindowからSegment2を復元し、Ctrl+TabでSegment1に戻った。[Windowの最小化表示](../../local/evidence/ui-fidelity/UIF-03-08/narrow-window-menu.jpg) |

両コピーのProjectとSegment2は入力に全バイト一致した。Ctrl+TabでSegment1へ戻った直後の再演奏では、48 kHzのCore Audio callbackで4音の発音区間に非ゼロフレームの増加を確認した。停止後は0 voices。書き出したSMFはUIF-03-06の4音のファイルと全バイト一致。ReleaseビルドとCTest 144件が成功し、候補ZIPの実行ファイルが検証候補と一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-08/verification.json) · [callbackログ](../../local/evidence/ui-fidelity/UIF-03-08/playback.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-03-08/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-08/release-archive.sha256)

### 受入と残差

Add New Tracksの表示と取消し、文書切替、文書別の履歴と保存値を受入。原版の図55はTimeSigの1行で、Macでは保存されている空のBandsも表示する。Segment2のInsertはMacでは子メニューが有効。原版ではEditを閉じた直後のCtrl+Tabで切替を確認できなかった回があり、MacはEsc後に切り替わった。3文書以上での原版の巡回順、最小化した原版子窓の扱い、実音の録音・聴取は未検証。[原版とMacのEdit比較に使った画像](../../local/evidence/ui-fidelity/UIF-03-08/mac-segment2-edit.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-08/accessibility.json) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-08/original.sha256)
