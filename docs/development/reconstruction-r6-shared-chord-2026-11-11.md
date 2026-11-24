# R6-01 Control Secondary の共有 Chord

Chord Track を持つ Segment を SegmentRef で `Control Secondary` に指定する。同じ Track Groups の Motif は、発音時に有効なコードから Music Value を MIDI 音高に変換する。演奏中の Pattern／Motif 試聴にも同じコードを渡す。

## 再現仕様

- **D／L**。DirectMusic の Style Track は `GUID_ChordParam` を制御 Segment に問い合わせ、Music Value、Play Mode、SubChord Level から MIDI 音高を得る。macOS の再生計画は元の音高指定を保持し、既存の音高変換を発音時に呼ぶ。[DirectX SDK の Control Segments](https://documentation.help/DirectMusic/controlsegments.htm)・[Styles](https://documentation.help/DirectMusic/styles.htm)・[Play Mode Flags](https://documentation.help/DirectMusic/dmusplaymodeflags.htm)
- **I**。発音時に有効な Control Secondary、Primary、再生準備時の和声の順に参照する。Chord Track は Track Groups が一致するものを Track Position 順に選び、制御 Segment の Start から進んだ音楽時刻を使う。物理位置にずれがある音符は、発音時に有効な Segment 上で論理グリッドの位置を参照する。Silent Chord と変換できない SubChord は、その位置の相対音符を消音する。
- **I**。音高の確定後に Band の移調と DLS Region の選択を行う。Chord の変更後も発音済みの音は同じ音高で終了する。固定音高の Style 音符と Sequence は記録済みの音高で発音する。Pattern／Motif の Variation は起動準備時の選択を使う。範囲 WAV は開始位置より前の制御と保持音を順にレンダリングする。

カーソル再生と演奏中の文書差し替えでは、開始位置より前に発音した相対音符を準備時の和声から復元する。過去の共有 Chord を含む保持音の復元、拍子のフォールバック、追加の起動条件を続ける。演奏中の Pattern 選択は後続の記録を参照する。[Style Track と共有 Command](reconstruction-r6-shared-command-2026-11-11.md)

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各103件、core ASan／UBSan 102件が成功した。`transport_shared_chord` はグループ別のフォールバック、論理グリッド、SubChord Level、Silent Chord、固定音高、保持音の Note Off、手動 Secondary、親のループを検査した。試験用 MIDI sink の発音・終了時刻を照合し、callback のメモリ確保・解放は0件だった。`segment_ref` はネイティブの Track Groups、Play Mode と SubChord Level が参照の解決後も保持されることを検査した。
- Release GUI で `Chord Relay Arrangement` の先頭に `Changing Figure` を、第2拍に Control Secondary の `Chord Cue` を配置し、Project を保存した。独立した RIFF 解析で二つの参照、GUID、相対ファイル名、Music Value と SubChord Level、制御側の Chord Track を確認した。保存後と別プロセスでの再読込後に、Motif の DLS Region の切替、Silent Chord をまたいだ保持音、Primary の音高への復帰を Core Audio callback で照合した。各回の DLS 発音は216,000フレームで、起動数超過は0件だった。
- GUI から書き出した48 kHz／16-bit stereo WAV の全384,000フレームは、元 DLS PCM からの独立計算と一致した。別プロセスで書き出した216,000フレームは全体の同区間と一致した。Project と4文書の SHA-256 は再演奏と書き出しの後も一致した。試験入力、callback ログ、照合コードは `local/evidence/r6-shared-chord/` にある。
- Release 版の30秒負荷試験は48 kHz／256 frames、8 Sequence Track、最大64 voicesで実施した。5,626 callback と14回の編集で処理期限超過は0件、callback の最長実行時間は0.52 msだった。

スピーカー出力の録音・聴取、物理 MIDI 機器、Windows 原版の動的比較は未実施。
