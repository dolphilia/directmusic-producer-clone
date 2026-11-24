# UIF-06-95 内蔵Patternから生成したChordのUndo／Redo

## 原版と比較入力

O。図17ではCtrl+Zの後に第2小節第2拍の `2DbM` が戻る。図19ではCtrl+Yの後に同小節の第1拍が `2CM` に戻り、第2拍は空く。両図に `^F` と内蔵Patternの1音が見える。本文は生成・Undo・Redoをそれぞれ保存し、3840／3072 clocksと4つのSubChordのroot 13／12を照合したと記録する。原版の保存ではChordMap参照の日付やコードレコードに一部差が残った。図17・19を個別に目視し、本文と両図のSHA-256が調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致することを確認した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-compose-chords.md#pattern-を使った場合) · [図17](../../legacy/windows/docs/analysis/original-gui/figures/compose-17-undo-pattern.jpg) · [図19](../../legacy/windows/docs/analysis/original-gui/figures/compose-19-redo-pattern.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-95/reference.sha256)

L。UIF-06-94で生成結果を保存した幅別のProject2を複製し、同じ幅で保存した生成前SGPに戻した。Projectのファイル一覧にあるSegment1の時刻とサイズ欄を比較入力に合わせた。空のChord Path、C1・C2が空のF候補1件、展開済みの内蔵Patternを使った。macOS 15.6.1のReleaseで、実行ファイルの署名領域を除いた内容は前回と一致した。[前回の比較入力](ui-fidelity-uif-06-94-2026-11-16.md#保存値と判定) · [幅別の入力ハッシュ](../../local/evidence/ui-fidelity/UIF-06-95/input-state.json)

## キー操作と表示

L。1280／900 pt、Retina 2×でCompose Chordsを実行し、生成結果を⌘Sで保存した。Editメニューの `Undo Compose Chords` と `Redo Compose Chords` を確認し、TimelineにフォーカスしてCtrl+Z、Ctrl+Yを実行した。Undoでは第2拍に `2DbM` が戻り、Redoでは第1拍に `2CM` が戻った。両状態で `^F`、Patternの1音と展開状態、カーソル位置を保持した。狭幅ではCtrl+Zから再クリックなしでCtrl+Y、通常幅では⌘Zから⌘⇧Zも確認した。キー直後のアクセシビリティ情報ではEditがフォーカス先として報告された。連続入力はどちらもTimelineの履歴に作用した。[通常幅のUndo](../../local/evidence/ui-fidelity/UIF-06-95/wide-undone-crop.png) · [通常幅のRedo](../../local/evidence/ui-fidelity/UIF-06-95/wide-redone-crop.png) · [両幅の画面比較](../../local/evidence/ui-fidelity/UIF-06-95/history-comparison.png) · [Ctrl+Z直後のアクセシビリティ情報](../../local/evidence/ui-fidelity/UIF-06-95/narrow-undone.txt)

## 保存値と判定

L。両幅で生成、Undo、Redoの各状態を⌘Sで保存した。Undo後のSGPは生成前と、Redo後は初回生成後と全バイト一致した。独立したRIFF読取で、Undo後のChordは1件で第2小節第2拍の3840 clocks、全4 rootは13。Redo後も1件で第1拍の3072 clocks、全4 rootは12だった。Chord Trackのヘッダー、ChordMap参照のGUIDと他9トラック、Segmentのメタデータを保持した。[独立照合](../../local/evidence/ui-fidelity/UIF-06-95/verification.json)

L。Redo後のProjectと、保存したUndo版SGPを入れたProjectの比較コピーを、幅別に別プロセスで開き直した。Undo版は `2DbM`、Redo版は `2CM` を表示し、どちらもPatternの1音を復元した。4コピーすべてで、別起動前後の各5ファイルの全バイトと更新時刻が一致した。Release CTestは `chord_map_compose` と `segment_composition` を含む145件が成功した。[通常幅のUndo版の別起動](../../local/evidence/ui-fidelity/UIF-06-95/wide-undo-reopened.jpg) · [狭幅のRedo版の別起動](../../local/evidence/ui-fidelity/UIF-06-95/narrow-redo-reopened.jpg) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-95/ctest-release.log)

図17・19を目視し、資料は10／17枚。既存の実装で、両幅のUndo／Redo、保存値と別起動を受入。Chordセルの枠と鍵盤表記の差、原版生SGPのバイト照合、実音の照合は保留。次はStyle1を参照するSegment2でChordMapを割り当てる。比較用のRedo版には、Style1参照・121.00 BPM・Band1を持つSegment2を保持した。[通常幅のProject](../../local/evidence/ui-fidelity/UIF-06-95/wide/Project2.pro) · [狭幅のProject](../../local/evidence/ui-fidelity/UIF-06-95/narrow/Project2.pro) · [資料台帳](../plans/macos-original-gui-source-register.md)
