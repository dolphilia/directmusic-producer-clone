# Chordmap参照とCompose Chordsの照合

2026-11-12（日本時間）。GUI-05Eの和声操作をmacOS arm64のReleaseで確認した。原版のProject2で観測された第1小節の空参照、第2小節のGroup FとCadence、第2拍の既存Chord、Compose Chordsの警告を、合成のProject2 Studyで照合した。既存Chordは比較用にroot 1のDbMを使った。成功時の原版動作は未観測のため、Macの生成規則はIとする。[原版の操作・保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md) · [原版のChord鍵盤](../../legacy/windows/docs/analysis/original-gui/seg-14-chord.md) · [合成入力の生成](../../local/evidence/gui05e-compose/fixture.cpp)

| Releaseの操作 | 確認結果 |
| --- | --- |
| Chordmap行の第2小節と第1小節を右クリック | 第2小節は網掛けと行選択。第1小節のInsertでモデルレスPropertiesを開き、未設定の `Empty` を表示した。候補をEscで閉じた保存値は `pfrf` 内の `stmp=0` だけだった |
| 2候補からChordmap1を選ぶ | Unused Mapに続く2件目を選択した。Undoは空の状態と全バイト一致し、Redoで同じ参照に戻った。保存値のGUIDと相対パスはChordmap1.cdpに一致した |
| 第2小節のSignpostと第2拍の既存Chordを編集 | Group FとCadenceを選び、`^F` と `sgnp` の3072 ticks、0起点小節1、`0x8020` を確認した。既存Chordの第4段のChord鍵盤とScale鍵盤でD♯を加え、第1〜3段と分かれた保存値を確認した |
| Chordmap割り当て済みでStyle／PatternなしのCompose Chords | Signposts行のボタンから `Unable to compose chords.` が出た。閉じて保存すると警告前と全バイト一致した。次のUndoは直前のScale編集を戻した |
| 内蔵Patternと外部Styleで生成 | 同じChordmapと `^F` を使用。Cancelでは保存バイト列が一致した。確定後は第2拍のDbMから C→F→G に置換し、1回のUndo／Redoで生成前後の保存バイト列を復元した |
| 保存したProjectを別起動 | Treeから両Segmentを開き、Chordmap1・`^F`・生成した3和音を確認した。各4.000秒の再演奏でCore Audio callbackのDLS／非ゼロが24,000 frames、自然終了した |

両Segmentの `cord` はrootが0、5、7、時刻が0、2304、3072 ticks。固定のMusic Valueを持つ相対音符がMIDI音高60、65、67のDLS Regionを使うことを、48 kHz、192,000 framesのWAVで照合した。第1小節第4拍のframe 72,000でCの1106からFの−2208へ、第2小節先頭のframe 96,000でGの3306へ切り替わった。発音は左chのみで各6,000 frames。内蔵Patternと外部Styleの生成後のWAVは全バイト一致した。音響録音・聴取はR0-04に残る。[独立読取](../../local/evidence/gui05e-compose/verify.py) · [照合結果](../../local/evidence/gui05e-compose/verified.json) · [外部Styleの再起動時callback](../../local/evidence/gui05e-compose/External-reopened.json)

Macでは選択したSignpost Trackのグループに重なる有効なChordmap Trackの先頭参照を使う。割り当て済みのStyleまたは内蔵Patternを確認してから、seed付きの生成を確定する。既存の重み付き経路・Cadence規則を使い、同一グループの最初のChord Trackに結果を一括保存する。参照の割り当てと生成の履歴は別。空参照の保存値は原版の観測、設定後の `pftr/pfrf/stmp/DMRF` はSDKに基づく。原版の `jzfr` によるProject関連付けの生成、Audition (Design) Onlyの実行用出力、SignpostのActivityとChord Inversionの原版画面は今回の照合範囲に残る。[DirectX SDKのファイル形式](https://documentation.help/DirectMusic/documentation.pdf) · [SDKのChordmaps](https://documentation.help/DirectMusic/chordmaps.htm)

Debug／ReleaseのCTestは各140件、core ASan／UBSanは139件が成功した。追加の回帰試験は空参照と不透明chunkの保持、割り当てと生成のUndo／Redo、前提不足での履歴保持、別グループのChordの保持、両経路の生成・保存・範囲WAVを検査する。[回帰試験](../../tests/segment_ref_tests.cpp) · [次の照合工程](../plans/original-gui-fidelity-plan.md#styleと和声の受入手順)
