# GUI-03 ノート操作、Snapと貼り付け

2026-11-11。原版の4/4で観測したC5・D5、Grid／Noneの挿入、矩形選択、Merge／Overwriteと履歴をMac Releaseで照合した。合成入力にはPChannel 1のC5（MIDI 60）とD5（MIDI 62）、同じSequenceのPChannel 2の音符、Expression、空の別Segmentを入れた。鍵盤のオクターブ表記を、原版のC5＝MIDI 60に合わせた。[ノートの保存記録](../../legacy/windows/docs/analysis/original-gui/seg-05-selection.md) · [Snapとポインター](../../legacy/windows/docs/analysis/original-gui/seg-07-note-gestures.md) · [貼り付けと履歴](../../legacy/windows/docs/analysis/original-gui/seg-05-clipboard-history.md)

## 実装

- 中央は移動、左右端は伸縮のポインターを出す。左端のドラッグは終点、右端のドラッグは開始位置を保つ。選択した複数音は同じ差分でプレビューし、解放時に1回の編集として保存する。Escapeでドラッグの編集を取り消せる。原版の観測ではドラッグ後の保存値が維持されたため、Macでの編集規則は推定とした。
- Snap ToにNone、Grid、Beat、Barlineを置き、Ctrl+E／G／T／Bを受ける。Gridは選んだPartの拍子から境界を求める。Noneは論理開始をGrid境界に置き、物理開始との差をoffsetへ保存する。既存の固定音価Snapも選べる。
- 矩形選択は対象Partのピアノロール内に収める。F11のSequence Propertiesは開始、終点、所属時刻をBar:Beat:Grid:Tickで表示し、複数音では共通する欄を残す。ロール上の右クリックでPasteのMerge／Overwriteを選べる。停止中のステータスは編集カーソルの位置を表示する。
- Overwriteは貼り付け先Partで開始位置が左端以上・右端未満の対象に作用する。個別選択のクリップは含まれる種類の音符とCCを置き換える。ルーラー範囲のクリップは対象Partの音符とCCの空きも反映する。先に鳴り始めた音符、範囲右端のイベント、別PChannelとraw MIDIイベントを保持する。この範囲規則は原版の既知例を満たすMac側の実装判断とした。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Sequence Properties](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Sequence保存処理](../../modules/formats/src/segment_edit.cpp)

## Releaseでの照合

| 操作 | 保存値 |
| --- | --- |
| D5の左端を伸ばす | 開始3264、長さ1343、終点4607、offset 576 |
| D5の右端を伸ばす | 開始3648、長さ1344、終点4992、offset 576 |
| D5の中央を右上へ移動 | MIDI 63、開始4032、長さ959、offset 576 |
| GridでD5を挿入 | 論理開始5568、offset 0、物理開始5568、長さ191、Velocity 100 |
| 同じセルにNoneでD5を挿入 | 論理開始5568、offset 64、物理開始5632、長さ96、Velocity 100 |

矩形でPChannel 1の2音を選んだとき、Propertiesに共通のVelocity 100、開始のBeat 1とTick 0が残った。選択済みの短音を再クリックしても2音の選択を保った。BeatとBarlineはショートカットで切り替えを確認した。

第4小節へのMergeでC5を9216、D5を12672 ticksに追加した。UndoとRedoの保存値は、それぞれ貼り付け前とMerge直後のファイルに全バイト一致した。第5小節の長音を切り取り、元の短音と同じ192 ticksへOverwriteすると、D5の論理開始−384、offset 576、長さ959が保存された。Overwrite、Cutを個別にUndoすると、それぞれCut直後とMerge直後に全バイト一致した。

別起動後に右クリックメニューの両モードを実行し、保存結果を照合した。同じクリップを別Segmentの6144 ticksへ貼り付け、そのUndoで別Segmentを元のバイト列へ戻した。元のSegmentはMerge時点の保存値を保った。全段階で同じSequenceのPChannel 2、Expression、TimeSigを維持し、Projectの差分は子文書の更新日時とサイズだった。

別プロセスで保存済みSegmentを再演奏し、48 kHz Core Audio callbackで最大振幅0.1466とStopを確認した。Debug／ReleaseのCTest各128件、core ASan／UBSan 127件が成功した。範囲右端、先に始まった音符、CCの種類、同じSequenceの別PChannel、raw MIDIを回帰試験に加えた。合成入力、操作ごとのSGP、独立RIFF検査、再演奏とCTestのログは `local/evidence/gui03-notes/` にある。[回帰試験](../../tests/segment_edit_tests.cpp)

Macでの挿入確認はダブルクリックで行った。Propertiesの時刻はBar:Beat:Grid:Tickの1欄で編集する。Insertキーの入力、原版のドラッグ中の値や上端操作、音響録音・聴取は未検証。GUI-03ではTempoの同拍内選択と6/8・Gridの操作を続ける。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)
