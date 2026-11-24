# VSEG-03 縦型Sequenceの単音と複数選択の編集

2026-11-24（日本時間）。縦型の鍵盤、音高と時刻への入力、選択・単音の移動と上下端の伸縮を同じ `Timeline` の選択と編集履歴へ接続した。追従表示は既存Transportの時刻を消費する。入力はTrack Groupの拍子マップと既存のSnapに従う。

通常Releaseの900 ptでC4の移動をドラッグ中にEscで取り消し、元のSGPを保持した。再度上へ61 pt、右へ20 ptドラッグすると、PChannel 1のMIDI 60、0 tickがMIDI 62、768 tickに変わり、長さ1,536 ticksと他の音符は一致した。横型へ戻してUndoし、保存物が入力と全バイト一致した。Redoで移動済みの値になり、別起動でも保持した。

単音の素材の由来は [VSEG-00](macos-vertical-segment-00-2026-11-24.md)。候補とCTestは [VSEG-07の実施記録](macos-vertical-segment-07-2026-11-24.md)。VSEG-07のケース領域に `final-edit-regression/` と独立RIFF読取、VSEG-01に `verify-edit.py` がある。

## 矩形選択からの編集

900 ptの通常Releaseで、同じ `Vertical Playback.pro` のPChannel 1にあるC4とE4を囲み、上へ61 pt、右へ20 ptドラッグした。途中でEscを押した試行は、保存後も入力と全バイト一致した。確定した試行は、C4とE4が0 tickから768 tick（第2拍）へ移り、音高はC4→D4とE4→F♯4になった。長さ1,536／768 ticks、他の音符は同じだった。横型に戻して1回のUndoを実行した保存物は入力と全バイト一致し、Redoで2音を回復した。縦型へ戻してアプリを終了し、別プロセスで開き直した保存物でも変更を確認した。

ケース領域 `local/evidence/vertical-segment/VSEG-03/` に候補 `Verified.app`、`binary.sha256`、`build.log`、157件成功の `ctest.log`、再現用の `verify-group.py`、`multiple-900/` の画面と保存物を置いた。

別のGroupの2トラックを縦ルーラーの同じ範囲で切り取り・貼り付けし、保存・別起動後もPChannel 1／2と音の長さが維持されることを確認した。単音の変更と再演奏は共通候補の統合手順にも含めた。[範囲とPChannel](macos-vertical-segment-02-2026-11-24.md) · [同一Projectの編集・再生](macos-vertical-segment-08-2026-11-24.md)

## Group 2の上下端とオフセット

900 ptの `VSEG-04/TempoCycle.app` で、Group 2の6/8・3分割のPChannel 2に、開始832 tick、長さ768 ticks、論理時刻768 tick、offset 64 ticksのC4を置いた。下端を上へドラッグすると開始896 tick、長さ704 ticksとなり、終端1,600 tickを保った。次に上端を上へドラッグすると開始896 tickを保持し、長さ1,472 ticksとなった。両操作でoffsetは64 ticksのまま、Group 1の音符にも変更はなかった。横型の2回のUndo／Redoで入力・編集後それぞれのSGPと全バイト一致した。別プロセスで縦型を復元して再演奏し、編集音の終端通過後のCore Audio callbackに非ゼロ出力があった。

`note-offset.cpp` と `note-offset-input/`、`verify-note-offset.py`、`note-offset.log` と `note-offset-900/` に生成・操作・保存値、画像、診断がある。[候補のハッシュとCTest](macos-vertical-segment-04-2026-11-24.md)

## 別文書への貼り付け

1280 ptの `VSEG-06/EchoClockVerified.app` で、縦型のPChannel 2からC4をコピーし、同じProjectの別SegmentにあるPChannel 1の1,536 tickへ貼り付けた。貼り付けたC4の物理時刻は1,536 tick、論理時刻は1,472 tick、長さ768 ticks、offset 64 ticksだった。コピー元と貼り付け先の既存G4は元の保存値を保った。横型からのUndo／Redoで編集前後のSGPと全バイト一致し、別起動で貼り付け先を開いて確認した。

`clipboard.cpp`、`clipboard-input/`、`verify-clipboard.py`、`clipboard.log` と `clipboard-1280/` に再現条件・保存物・画像を置いた。[候補とCTest](macos-vertical-segment-06-2026-11-24.md)
