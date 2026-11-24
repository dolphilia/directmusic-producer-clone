# UIF-05-48 再読込直後のSelection 0〜0から終点を検索

## 原版の観測

O。再読込したSfxCowはLoop and Release、Start 25,541、End 42,921、Length 17,381、両Lockオフ。Selectionは0〜0で、Length 1。Snap To Zeroはオフ、Set Loop From Selectionは灰色、Find Best Loop End From Selectionは有効だった。検索後はStartと方式を保ち、End 25,875、Length 335。Wave面にフォーカスを戻してEditからUndoすると、青線とEnd 42,921が復元された。Undo時の画像では下段に14,853のカーソルがある。[再読込直後の右クリック](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-62-reopened-snap-menu.jpg) · [終点検索の結果](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-63-best-with-zero-selection.jpg) · [Undo後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-75-undo-zero-selection-best-via-menu.jpg)

D。配布版のコードではSelectionの両端が同じ場合に検索上限をWave末尾へ拡張する。配布版由来のPCMで128サンプルの比較を独立に計算し、境界25,876で絶対差の合計146,324を得た。画面のEndはその1サンプル手前。[配布版の命令抜粋](../../local/evidence/ui-fidelity/UIF-05-46/search-original.txt) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-48/verify.py)

## macOS Release版の変更と照合

L。修正前はSelection 0〜0で両コマンドが灰色だった。通常の波形面ではループがあれば終点検索を有効にし、Set Loop From Selectionは有効な範囲があるときに使えるようにした。空の範囲からの探索は既存の末尾への拡張を使い、短いWaveやステレオに使う従来の探索にも拡張後の範囲を渡す。試験用WVPはUIF-05-47の長いループをLoop and Releaseに切り替えて保存し、幅ごとに別プロセスで開いた。[修正前のメニュー](../../local/evidence/ui-fidelity/UIF-05-48/before-menu.jpg) · [WaveEditor](../../apps/desktop/src/editors/WaveEditor.cpp) · [検索と範囲の処理](../../modules/formats/src/wave_edit.cpp)

L。1280／900 ptとも新しいプロセスではSnapがオンだったため、試験のために手動でオフにした。Shift+F10で開いた波形メニューで両項目の有効・無効を確認した。右クリック試行では修正版のメニューを採取できなかった。1280 ptの検索後は原版と同じファイル形式表示で、900 ptではフォーカスを得るための波形先頭クリックにより0サンプルの赤線と時刻表示が加わった。両幅で検索後のStart 25,541、End 25,875、Length 335、Selection 0〜0を確認。波形にフォーカスを戻し、Editの **Undo Find Best Loop End** で方式を保持したままEnd 42,921とLength 17,381に復元した。Undo時のカーソル位置は、フォーカスを戻すクリック位置に応じて原版画像と異なる。[1280 ptの検索後](../../local/evidence/ui-fidelity/UIF-05-48/main-searched-props.jpg) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-05-48/narrow-menu.jpg) · [900 ptのUndoメニュー](../../local/evidence/ui-fidelity/UIF-05-48/narrow-edit.jpg) · [900 ptのUndo後](../../local/evidence/ui-fidelity/UIF-05-48/narrow-undo-props.jpg)

キー操作で修正を受入。検索前の保存WVPとUndo後のWVP、PCM、PRO、両SGPは全バイト一致した。Release CTest 145件成功。試験用の分離バンドルは初回起動が終了コード137だったため、Releaseを複製し直し、分離後のバンドルをアドホック署名して起動した。音声試験は実施していない。[検証結果](../../local/evidence/ui-fidelity/UIF-05-48/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-48/ctest-release.log)
