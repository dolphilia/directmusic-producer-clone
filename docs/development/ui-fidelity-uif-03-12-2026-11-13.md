# UIF-03-12 SequenceのSnap Grid／Noneと挿入

## 原版の根拠と受入条件

- O。4/4、停止中、横ズーム2段。Snap ToはNone、Grid、Beat、Barlineの順で、Ctrl+E／G／T／Bが右欄に並ぶ。図03ではGrid、図22ではCtrl+Eを押した後のNoneにチェックがある。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-07-note-gestures.md#同じ時刻音高に-grid-と-none-で挿入) · [照合した図版](../../local/evidence/ui-fidelity/UIF-03-12/original.jpg)
- O。第2小節のグリッド線の間、D5行の同じ横位置に挿入すると、GridはNote 00:03.625、NoneはNote 00:03.666。原版SGPではGridの論理開始・オフセット・物理開始・長さが5568／0／5568／191、Noneが5568／64／5632／96 ticks。音高62、Velocity 100、PChannelフィールド0。Undoで元の2音が残り、GridのUndoでは横ズームを保ったまま縦の表示が元に戻った。[Gridの挿入](../../legacy/windows/docs/analysis/original-gui/figures/note-17-grid-insert.jpg) · [Noneの挿入](../../legacy/windows/docs/analysis/original-gui/figures/note-25-none-insert.jpg)
- L。変更前のMacのSnap Toは4項目に続けて細分値を表示し、ショートカット欄がなかった。同じ位置のNone挿入でNote 00:03.667を表示した。[変更前のメニュー](../../local/evidence/ui-fidelity/UIF-03-12/before-menu.jpg) · [変更前の挿入](../../local/evidence/ui-fidelity/UIF-03-12/before-none.jpg)

1. ピアノロールのSnap Toで4項目の順序・右欄・チェックを照合し、Ctrl+GとCtrl+Eが選択を切り替えることを確かめる。
2. 1280 ptと900 ptで同じD5位置にGridとNoneでそれぞれ挿入し、Note欄と保存値を原版と照合する。各Undo後に元の2音と入力SGPの全バイト一致を確かめる。
3. 保存したNoneの文書を別プロセスで開き、開始・長さをSMFと再演奏で照合する。

## 実装とReleaseでの照合

SequenceのピアノロールのSnap Toを4項目にそろえた。右欄のCtrl+E／G／T／Bとキー処理は同じ項目定義を参照する。1280 ptで4つのキーを順に押し、対応する項目だけにチェックが付くことを確認した。900 ptではCtrl+G／Ctrl+Eとチェックを照合した。1/4などの細分値は既存のSnapツールバーとピアノロール以外のコンテキストメニューから選べる。[Snapの実装](../../apps/desktop/src/editors/Timeline.cpp) · [Gridのメニュー](../../local/evidence/ui-fidelity/UIF-03-12/main-snap-crop.png) · [900 ptでNoneのメニュー](../../local/evidence/ui-fidelity/UIF-03-12/narrow-menu-none.jpg)

Note欄ではミリ秒未満を切り捨てる。4/4・120 BPM、横ズーム2段で150 pt／小節、縦ズーム1段で12 pt／半音。各幅で、グリッド線の間の同じ横位置をD5行でクリックした。1280 ptと900 ptで右クリックのInsert Noteを選び、900 ptではEdit → Insert → Insert Noteからも照合した。各モードの両幅と両経路の保存物は全バイト一致した。[Note欄の実装](../../apps/desktop/src/Main.cpp) · [1280 ptでGrid](../../local/evidence/ui-fidelity/UIF-03-12/main-grid.jpg) · [900 ptでNone](../../local/evidence/ui-fidelity/UIF-03-12/narrow-none-context.jpg) · [入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-12/prepare.py)

| Snap | Note欄 | 論理開始 | オフセット | 物理開始 | 長さ |
| --- | --- | ---: | ---: | ---: | ---: |
| Grid | `00:03.625` | 5568 | 0 | 5568 | 191 |
| None | `00:03.666` | 5568 | 64 | 5632 | 96 |

両方の挿入音がMIDI 62、Velocity 100、PChannelフィールド0で、表の時刻と長さは原版に一致した。各幅・各モードのCtrl+ZでNote欄が空になり、保存後のSGPは入力と全バイト一致した。挿入時も元の2音と他のRIFFリーフを保持した。[検証結果](../../local/evidence/ui-fidelity/UIF-03-12/verification.json) · [Undo後](../../local/evidence/ui-fidelity/UIF-03-12/narrow-undo-none-context.jpg) · [保存物のSHA-256](../../local/evidence/ui-fidelity/UIF-03-12/output.sha256)

別プロセスでNoneのSGPを開き、挿入したD5を選ぶとNote 00:03.666、Offset 00:00:00.000だった。SMFはC5の192→383、元のD5の3648→4607、挿入したD5の5632→5728 ticks。48 kHzのCore Audio callbackで3音の区間に非ゼロフレームの増加を確認し、停止後は0 voices。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルが検証候補に一致した。[別起動の選択](../../local/evidence/ui-fidelity/UIF-03-12/reopened-selected.jpg) · [SMF](../../local/evidence/ui-fidelity/UIF-03-12/reopen/Segment1.mid) · [callbackログ](../../local/evidence/ui-fidelity/UIF-03-12/playback.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-03-12/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-12/release-archive.sha256)

### 受入と残差

Snap Toの順序・キー・チェック、GridとNoneのNote欄・挿入・Undoを受入。原版のInsertキーはmacOSのComputer Useが送信に対応していないため、Macではメニューから挿入した。原版のGridのUndoで縦ズームが戻る挙動に対し、Macはズームを保持する。停止中のOffsetは原版の両挿入画像で00:00:03.791、MacではGridで00:00:03.625、Noneで00:00:03.667だった。原版のOffsetがこの値になった条件と、実音の録音・聴取は未照合。[原版のUndoとステータスバー](../../local/evidence/ui-fidelity/UIF-03-12/original.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-12/accessibility.json)
