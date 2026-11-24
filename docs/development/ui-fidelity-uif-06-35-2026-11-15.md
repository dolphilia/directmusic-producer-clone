# UIF-06-35 Unlink Part Reference直後の表示と保存

## 原版の図と入力

O。図14・15を個別に目視した。図14ではL13のヘッダーメニューに有効なUnlink Part Referenceがある。図15では13の頭のLが消え、第3小節の青いSineが上下に残り、第4小節の緑・赤のマーカーも見える。原版記録では解除直後のPChannel 11／13の `ppfd` がともに1→0となり、両参照は同じPart GUIDを指す。本文と2図のSHA-256はコミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` に一致した。原版の解除直後のSGP実物は作業資料と指定コミットに見つからず、原版保存値の根拠は記録本文と比較表とした。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#リンク解除の直後と解除後の独立編集) · [図14](../../legacy/windows/docs/analysis/original-gui/figures/patcc-14-unlink-menu.jpg) · [図15](../../legacy/windows/docs/analysis/original-gui/figures/patcc-15-unlinked-preserved.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-35/reference.sha256)

D。UIF-06-34の同一マスクで演奏したSSBirdを複製した。L11の2表示はマスク3／3、L13は1。11・13が共有するPartに27ノート、231曲線、第4小節のEnter／Exit 2レコードがある。独立のPChannel 12を含む3参照と2つのPartがある。[入力の来歴](ui-fidelity-uif-06-34-2026-11-15.md)

## macOS Release版での変更と照合

L・D。変更前の1280 ptでメニューを実行すると、保存時に13用のPartが複製され、11と13のGUIDが分かれた。解除時は編集リンクのビットを更新し、L表示と参照間の選択共有をそのビットに従わせた。解除後に同じPartを参照している間は、実際に内容が変わる編集で対象を別のPartへ移す。同じPartRefの複数表示は同じ編集対象として扱う。既存のPattern Trackテストで解除のUndo／Redo、保存・再読込、同じ曲線値を適用した場合の保存バイト一致、最初の編集が選んだPartRefだけに反映されることを確認した。[変更前の保存](../../local/evidence/ui-fidelity/UIF-06-35/baseline/SSBird.sgp) · [解除と編集の実装](../../modules/formats/src/style.cpp#L438) · [既存試験の拡張](../../tests/segment_ref_tests.cpp#L687)

L。1280／900 ptでL13のヘッダーを右クリックし、有効なUnlink Part Referenceを確認した。Escで閉じるとL13の表示が残り、解除を実行するとLが消え、メニュー項目が無効になった。上下のSine、下段の第4小節のマーカーと選択中の淡黄色の鍵盤を保持した。1280 ptでは上段のマーカーも同時に表示し、900 ptでは別起動後に縦スクロールを戻して確認した。UndoでLが戻り、Redoで再び消えた。両幅の別起動で11の2表示と13の解除、VariationとCC展開を復元した。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-06-35/wide-menu.jpg) · [1280 ptの解除直後](../../local/evidence/ui-fidelity/UIF-06-35/wide-unlinked.jpg) · [900 ptの解除直後](../../local/evidence/ui-fidelity/UIF-06-35/narrow-unlinked.jpg) · [900 ptの無効項目](../../local/evidence/ui-fidelity/UIF-06-35/narrow-disabled.jpg) · [900 ptで復元したL11の位置](../../local/evidence/ui-fidelity/UIF-06-35/narrow-reopened-l11.jpg)

D。両幅のEsc後とUndo後のSGPは入力と全バイト一致した。解除直後とRedo後の保存差は、11・13の `ppfd` の各1バイトだけだった。共有GUID、2つのPart、3参照、27ノート、231曲線、Grid index 12のマーカー2レコードを保持した。プロジェクトの他21ファイルは入力と一致した。[保存版](../../local/evidence/ui-fidelity/UIF-06-35/wide/SSBird.sgp) · [バイトと画面の照合](../../local/evidence/ui-fidelity/UIF-06-35/verification.json)

L・D。両幅の別起動でPlay From Startから3.600秒の自然終了まで収録した。48 kHzのCore Audio callbackはDLSフレーム100,745、MIDI収録ドロップ0だった。収録SMFと0〜4,608 tickの48 kHzステレオWAVは、両幅ともリンク中のUIF-06-34と全バイト一致した。Release CTestは145件成功した。[別起動のSMF](../../local/evidence/ui-fidelity/UIF-06-35/narrow-reopened.mid) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-06-35/narrow.wav) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-35/ctest-release.log)

## 受入と残項目

図14・15のメニュー、取消し、解除直後の表示と保存、Undo／Redo、別起動と再演奏を受入。macOSのメニューはウィンドウ内に収まる位置に表示される。原版の解除直後のファイル、物理MIDI、実音は未照合。次は13だけに追加する下降曲線と第5小節のマーカーをGUIで照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
