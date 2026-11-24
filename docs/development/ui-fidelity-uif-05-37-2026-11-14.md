# UIF-05-37 Wave保存後の項目値と参照元値

## 原版の観測

O。Waveの始点を17,600へ、終点を36,543へドラッグし、終点だけをUndoして17,600〜33,010を結び直す。Waveを保存して戻ると、既存のClock Time項目と新規のMusic Time項目は白い編集欄に22,008〜33,010、灰色の参照元欄に17,600〜33,010を示す。始点だけをドラッグして保存した別の試行では、開いたままのClock Time項目の灰色欄は22,008だった。追試でも、参照するSegment子窓の再作成は新しい値を表示し、開いたままの別Segmentには旧値が残った。Undo、Redo、数値の確定はWaveの保存を待たずに灰色欄へ反映された。[既存項目](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-41-existing-after-second-source-edit.jpg) · [新規項目](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-43-new-after-second-source-edit.jpg) · [始点だけを変更した回](../../legacy/windows/docs/analysis/original-gui/figures/waveloop-91-compare-existing-after-save-b.jpg) · [参照元表示の追試](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-reference-refresh.md)

## macOS Release版との照合

L。UIF-05-35の配布版SfxCow由来WVPとMusic Time Segmentを複製した。既存項目は原版の記録と同じPChannel 12、開始0、持続14,483,039 × 100 nsで作成した。Music Time項目はPChannel 1、Variation 1、開始192クロック、持続2,225クロック。両項目の `waih` と `wvcu` は22,008〜33,010で開始した。同じ入力を1280／900 ptで使用し、端点の値を揃えるため前ケースと同じくSnap To Zeroをオフにした。[検証入力の生成](../../local/evidence/ui-fidelity/UIF-05-37/fixture.cpp)

L。ドラッグでは、参照中のTimelineごとに最初のドラッグ直前のループ範囲を表示用に保持する。Waveだけの保存とPropertiesの閉じ直しではこの範囲を使う。Undo／Redoやドラッグ以外のWave編集を確定したときは、表示用の保持値を消して現在のWaveを読む。Timelineを閉じて開き直す場合も現在のWaveを読み、項目の再生・保存用ループは独立して扱う。[参照元範囲の反映](../../apps/desktop/src/Main.cpp#L3870)

L。1280 ptの最初の試行で始点だけを動かし、既存のClock Time項目の灰色のStartが保存前も22,008であることを確認した。Waveを保存した後に両段を開き直すと、両方の灰色欄に22,008が残った。続けて終点を移動してUndoし、Waveを保存した。900 ptでは始点・終点・Undo・Wave保存を続けて行った。両幅ともLoopオン、白いStart 22,008、灰色のStart 17,600を表示した。終点は白・灰色とも33,010、長さは白11,003、灰色15,411。Clock Timeの開始は499.0476 msと399.0930 ms、Music Timeでは `1:2:2:-1` と `1:2:1:37`。浮動シートのClock Timeは単一入力欄を継続した。[1280 ptの保存後の旧値](../../local/evidence/ui-fidelity/UIF-05-37/main-clock-drag-saved.jpg) · [1280 ptのClock Time](../../local/evidence/ui-fidelity/UIF-05-37/main-clock-after-undo.jpg) · [1280 ptのMusic Time](../../local/evidence/ui-fidelity/UIF-05-37/main-music-after-undo.jpg) · [900 ptのClock Time](../../local/evidence/ui-fidelity/UIF-05-37/narrow-clock-after-undo.jpg) · [900 ptのMusic Time](../../local/evidence/ui-fidelity/UIF-05-37/narrow-music-after-undo.jpg)

L。別の1280 pt試行ではWaveを未保存のまま、Clock Timeの子窓だけを閉じて開き直した。Clock Timeの灰色欄は17,600、開いたままのMusic Timeは22,008を表示した。その試行を破棄した後、WVPは入力と全バイト一致した。保存した2試行のWVPは全バイト一致し、入力との差は `wsmp` の開始と長さのみ。PCM・形式・GUID、両SGPとPROは入力と全バイト一致した。Release CTest 145件成功。[開き直したClock Time](../../local/evidence/ui-fidelity/UIF-05-37/child-clock-reopen.jpg) · [開いたままのMusic Time](../../local/evidence/ui-fidelity/UIF-05-37/child-music-still-open.jpg) · [RIFFと画面の独立照合](../../local/evidence/ui-fidelity/UIF-05-37/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-37/ctest-release.log)

参照元の保存、両幅の白値と灰色値、始点だけを保存した場合の旧値、両SGPの保持を修正して受入。追試全体のRedo・数値確定、Projectを閉じた後の再読込、音声比較はこのケースでは未検証。検証用アプリのBundle IDを変えて入力先を分離し、実行ファイルはReleaseと同一。
