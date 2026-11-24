# UIF-05-45 Wave保存後のUndo

## 原版の観測

O。SfxCowのForwardを25,541〜36,543、Length 11,003で保存すると、EditのUndoとRedoは灰色だった。Ctrl+Zを2回押しても値は同じ。上段のLoop Lockをオンにしたまま青線を `(753, 143) → (781, 143)` に動かすと、27,269〜38,271に移動し、Editの先頭に `Undo Modify Loop` が出た。1回で25,541〜36,543に戻り、Selectionの15,798とLength 1は保持された。[保存直後のEdit](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-24-edit-menu-after-locked-drags.jpg) · [追加ドラッグ後のEdit](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-26-edit-menu-before-save.jpg) · [Undo後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-27-undo-locked-drag-before-save.jpg)

## macOS Release版の変更と照合

L。修正前は保存直後も `Undo Modify Loop` が有効で、Ctrl+Zを1回押すと17,600〜28,602に戻った。通常の波形面でループを編集したWaveでは、保存の成功時にその文書のUndo／Redoを空にする。失敗時は履歴を保持する。追加のWave Toolsでのみ行った編集や他の文書の保存には従来の履歴を適用する。既存の文書履歴テストにWave保存の失敗・成功、次の編集のUndo、Segment側の履歴保持を追加した。[修正前のEdit](../../local/evidence/ui-fidelity/UIF-05-45/before-saved-menu.jpg) · [保存時の履歴処理](../../modules/project/src/document.cpp) · [Wave側の適用](../../apps/desktop/src/editors/WaveEditor.cpp)

L。UIF-05-44の配布版PCM由来のWVPを使い、Retina 2倍、Zoom 1:64の1280／900 ptで `File → Save SfxCow.wvp` を実行。EditのUndo／Redoは両方灰色で、Ctrl+Zを2回押しても25,541〜36,543を保った。追加の青線ドラッグは波形左端からの相対位置を揃え、画面上の1,510→1,566 pxで27,269〜38,271になった。Editの `Undo Modify Loop` を選ぶと緑と青が保存位置に戻り、灰色のLength 11,003、Loop Lockオン、下段の15,798を保持した。MacのEditにはPaste OverwriteやInsertなどの追加項目があり、浮動Propertiesは確認時にF11で開き直した。[900 ptの保存直後](../../local/evidence/ui-fidelity/UIF-05-45/narrow-saved-menu.jpg) · [1280 ptの追加ドラッグ後](../../local/evidence/ui-fidelity/UIF-05-45/main-moved-menu.jpg) · [900 ptのUndo後](../../local/evidence/ui-fidelity/UIF-05-45/narrow-undone.jpg)

L。保存直後・追加ドラッグ直後・Undo後のWVPは全バイト一致し、両幅で同じSHA-256だった。独立に読んだ `wsmp` はForward 0、Start 25,541、Length 11,003。PCM、`smpl`を含むその他のチャンクの内容、PRO・両SGPは入力と一致した。この試験の原版WVPの控えは作業ツリーにないため、原版とのバイト比較は未確認。別プロセスで同じWVPを開き、Forward、両端とLengthを復元した。再読込時のLoop Lockはオフだった。[別起動のProperties](../../local/evidence/ui-fidelity/UIF-05-45/reopen-props.jpg) · [バイトと操作の照合](../../local/evidence/ui-fidelity/UIF-05-45/verification.json)

修正して受入。ReleaseビルドとCTest 145件が成功した。音声試験は実施していない。[CTest](../../local/evidence/ui-fidelity/UIF-05-45/ctest-release.log)
