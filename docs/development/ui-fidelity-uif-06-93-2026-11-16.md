# UIF-06-93 SignpostコードのF列への割当

## 原版と比較入力

O。図12では、Signpost表の `2CM` のFセルが青くなり、白い `X` が表示される。C1・C2と他のグループ列は空で、次の行のSPには `<new>` がある。左のChord Pathには節点がない。本文はFセルをクリックしてCtrl+SでChordmap1.cdpを保存したと記録する。本文と図12のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#グループ-f-を割り当てる) · [図12](../../legacy/windows/docs/analysis/original-gui/figures/compose-12-group-f.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-93/reference.sha256)

L。UIF-06-92で保存したProject2から幅ごとの比較コピーを作った。Chordmap1は空のChord Pathと未割当の `2CM` 1件を持つ。変更前はFのクリックでセルが青くなり、割り当てと文書の保存状態はクリック前のままだった。終了後の比較用5ファイルは全バイトと更新時刻が一致した。[比較入力](ui-fidelity-uif-06-92-2026-11-16.md#保存値と判定) · [変更前のFセル](../../local/evidence/ui-fidelity/UIF-06-93/baseline-table.png)

## 割り当てと復元

L・I。1〜7・A〜Fの各セルが対応するグループビットを切り替えるようにした。割り当て済みのセルには `X` が出て、選択中は青地に白文字となる。同じセルで解除でき、操作を1回ずつUndoできる。CDPを更新するときは対応する1ビットを切り替え、他の割り当てや保存済みの未知ビット、フラグを保持する。図12は割り当て直後を示す。解除とキー操作はMac版で照合した。[セルの実装](../../apps/desktop/src/editors/ChordMapEditor.cpp#L137) · [CDPの更新処理](../../modules/formats/src/chord_map.cpp#L330) · [既存ビットの回帰テスト](../../tests/harmony_tests.cpp)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で、TreeのChordmap1からDesignerを開いてFセルをクリックした。両幅でFに白い `X` が出て、他のグループは空、C1・C2は空欄、Chord Pathは空のままだった。通常幅では1も割り当て、Fをクリックで解除し、Returnで再割り当てして1を保持した。狭幅ではFだけの状態から同じセルをクリックして未割当に戻し、UndoでFを復元した。両幅とも元のF割り当てをUndoすると未割当、RedoするとFだけになった。[通常幅の表](../../local/evidence/ui-fidelity/UIF-06-93/wide-group-f.png) · [狭幅の表](../../local/evidence/ui-fidelity/UIF-06-93/narrow-group-f.png) · [Returnで再割り当て](../../local/evidence/ui-fidelity/UIF-06-93/wide-return-key-f.txt) · [最後のFを解除](../../local/evidence/ui-fidelity/UIF-06-93/narrow-f-clear.txt)

## 保存値と判定

L。両幅で初回割り当て後、Undo後、Redo後のCDPを保存した。Undo後の3986バイトは入力と、Redo後は初回割り当て後と全バイト一致した。独立したRIFF読取で、Fを割り当てたCDPの差は `spsh` のグループマスクを0から `0x20` に変えた1バイトだけだった。SubChord、Cadence、Chord PathとGUIDを保持し、Segment1の参照先GUIDと一致した。Project2.proの差はCDPの更新時刻欄だった。2本のSGPとSTPは全バイトと更新時刻が一致した。[独立照合の結果](../../local/evidence/ui-fidelity/UIF-06-93/verification.json)

L。保存後に通常終了し、別プロセスで起動して両幅のFだけの割り当てを確認した。通常幅でSPを開くと再び `2C` と `M` が表示された。別起動前後の各5ファイルは全バイトと更新時刻が一致した。Release CTestはChordMapの既存ビット保持を追加確認した `chord_map_graph` を含む145件が成功した。[狭幅の別起動](../../local/evidence/ui-fidelity/UIF-06-93/narrow-reopened.jpg) · [通常幅の別起動後のProperties](../../local/evidence/ui-fidelity/UIF-06-93/wide-reopened-properties.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-93/ctest-release.log)

図12を目視し、資料は6／17枚。F割り当ての操作と表示、Undo／Redo、保存と別起動を修正して受入。文字と枠の細部、原版生CDPとの直接比較は保留。一致候補を使うCompose Chordsは次のケースへ引き継ぐ。[資料台帳](../plans/macos-original-gui-source-register.md)
