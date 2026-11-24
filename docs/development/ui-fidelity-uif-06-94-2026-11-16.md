# UIF-06-94 内蔵PatternとFの候補からChordを生成する

## 原版と比較入力

O。図14ではTreeのSegment1へ戻った直後に、第2小節第2拍の `2DbM`、同小節の `^F` と内蔵Patternの1音が表示される。図15ではSignpostsの音符ボタンを押した直後に第2小節先頭へ `2CM` が入り、第2拍は空になる。本文は確認画面が出ず、Patternの1音と `^F` を保持したと記録する。両図を個別に目視し、本文と両図のSHA-256が調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致することを確認した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#pattern-を使った場合) · [図14](../../legacy/windows/docs/analysis/original-gui/figures/compose-14-return-pattern.jpg) · [図15](../../legacy/windows/docs/analysis/original-gui/figures/compose-15-generate-pattern.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-94/reference.sha256)

L。UIF-06-93のProject2から幅別に比較用の5ファイルを複製した。Chordmap1は空のChord PathとFに割り当てた `2CM` 1件を持ち、C1・C2は空欄。変更前のReleaseでは同じボタンでSeedの確認画面が出て、Composeを選ぶと節点の追加を求めるエラーになった。変更前の試行後、5ファイルの全バイトと更新時刻が入力と一致した。[比較入力](ui-fidelity-uif-06-93-2026-11-16.md#保存値と判定) · [変更前の確認画面](../../local/evidence/ui-fidelity/UIF-06-94/baseline-confirmation.jpg) · [変更前のエラー](../../local/evidence/ui-fidelity/UIF-06-94/baseline-error.jpg)

## 生成と選択

L・I。空のChord Pathでも、Signpost行からグループの一致するコードを選び、トラックの拍子で求めた小節先頭に配置する。GUIでは候補がある空のPathからの生成にSeed 0を使う。既存の節点があるPathはSeedの入力経路を使う。空のPathで候補が複数あるときは現行の乱数器で選ぶ。C1・C2がある場合は直前の小節の第1拍と第3拍に置く方式を採用した。複数候補の選び方、Cadenceの競合時の動作、節点のあるPathでの原版操作は後続資料で照合する。[生成処理](../../modules/formats/src/compose_chords.cpp#L48) · [GUIの入口](../../apps/desktop/src/Main.cpp#L6605) · [後続の原版資料](../../legacy/windows/docs/analysis/original-gui/seg-14-chord-path.md#c1-と-c2-を同じ小節に入れる)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で、Chordmap1のDesignerからTreeのSegment1へ戻った。原版の図に合わせてPatternを展開し、生成前に表示設定を保存した。 `DMPT` の差はPart参照の表示設定 `pprl` の追加で、ノートとPatternの演奏データは入力と全バイト一致した。両幅で `^F` を選択し、Compose Chordsを1回クリックすると確認画面を経ずに生成された。濃い選択帯が消え、 `^F` と1音が残った。第2小節先頭が `2CM` になり、第2拍の `2DbM` が消えた。カーソル時刻はクリック前後で同じだった。原版とのChordセルの枠、カーソルの初期位置、Patternの鍵盤のオクターブ表記には差がある。[通常幅の生成直前](../../local/evidence/ui-fidelity/UIF-06-94/wide-selected-crop.png) · [通常幅の生成直後](../../local/evidence/ui-fidelity/UIF-06-94/wide-generated-crop.png) · [狭幅の生成直後](../../local/evidence/ui-fidelity/UIF-06-94/narrow-generated-crop.png)

## 保存値と判定

L。両幅でSegmentとProjectを保存し、独立したRIFF読取でChord Trackのコード1件を照合した。第2小節第2拍の3840 clocksから第1拍の3072 clocksに変わり、4つのSubChordのrootは13から12に変わった。生成されたChord Trackは両幅で全バイト一致した。生成前にPatternの表示設定を保存した時点からは、対象のChordリスト以外の9トラック、Chord TrackのヘッダーとSegmentのメタデータが全バイト一致した。ChordMap参照のGUIDはCDPと一致し、CDP、Segment2.sgp、Style1.stpの全バイトと更新時刻を保持した。Project2.proの差はSegment1の更新時刻とサイズ欄だった。[独立照合の結果](../../local/evidence/ui-fidelity/UIF-06-94/verification.json)

L。両方の保存済みProjectを個別のプロセスで既定の1280 ptで開き直し、 `2CM` と1音が復元された。別起動後は各5ファイルの全バイトと更新時刻が一致した。Release CTestは空のPathの生成と候補なしの回帰を追加した `chord_map_compose`、既存の `segment_composition` を含む145件が成功した。[別起動](../../local/evidence/ui-fidelity/UIF-06-94/wide-reopened.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-94/ctest-release.log)

図14・15を目視し、資料は8／17枚。空のChord PathとFの1候補での即時生成、選択解除、保存値と別起動を修正して受入。原版の生SGPとの直接比較、表示の残差、生成した和音での実音の録音・聴取は保留。図17・19のUndo／Redoでは、幅別の生成前SGPを使い、同じセッションで生成から操作する。[次回用の生成前SGP](../../local/evidence/ui-fidelity/UIF-06-94/wide-before-compose.sgp) · [資料台帳](../plans/macos-original-gui-source-register.md)
