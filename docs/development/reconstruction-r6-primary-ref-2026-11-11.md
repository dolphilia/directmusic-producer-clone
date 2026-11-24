# R6-01 SegmentRef の Primary 切替

Timeline の SegmentRef をダブルクリックし、Target、Role、Boundary を選ぶ。Primary を選ぶと指定位置で再生中の Segment から参照先に切り替わる。Role と境界はネイティブ `sgih` の Play Flags に保存する。Secondary は重ねて演奏する。Control Secondary の設定と未対応のフラグは保存し、再生準備時に通知する。

## 再現仕様

- **D／L**。DirectMusic の演奏には一つの Primary があり、指定した時刻で置き換えられる。旧 Windows 再構築版の試験では Play Flags `0x00000000` の SegmentRef を作成し、切替先の発音とセッションの継続を検査する。[DirectX SDK の Playing Segments](https://documentation.help/DirectMusic/playingsegments.htm)・[Segment Timing](https://documentation.help/DirectMusic/segmenttiming.htm)・[旧 Windows の Segment Trigger 試験](../../legacy/windows/tests/producer/segment_trigger_tests.h)
- **I**。macOS の callback は物理時刻と既存の Grid／Beat／Bar／Play Marker 判定を使う。切替サンプルで旧 Primary の音源と外部 MIDI をリセットし、参照先の Start、Tempo、Meter、Loop、Band、Lyric を使う。Primary から起動した Secondary とその入れ子は、切替後も自身の終端まで進む。複数の Primary 指示が同じサンプルに重なったときは、現在の Primary、Secondary の起動順、各 Track の格納順で最初の指示を採る。切替先の Start にも指示があれば、同じサンプルで次の切替に進む。
- **I**。Transport と開いている Timeline は、切替後の音源名・位置・テンポ・歌詞を表示する。Play From Start は選択中の元 Segment を改めて開始する。カーソル再生はその位置から元 Segment を試聴する。再生中の文書更新では同じ参照先の音楽時刻を保ち、その演奏計画を再構成する。この再構成で、以前の Primary から持ち越した Secondary は終了する。
- **I**。WAV は選択した元 Segment の範囲をフレームに換算し、その長さに切替後の演奏を収める。切替指示が範囲の開始より前にある場合は、書き出し側で先行区間を処理してから指定範囲を保存する。先行区間も取り消せる。ここでの切替は選択した範囲の末尾を延長しない。
- Control Secondary による共有 Tempo／Chord／Command／Mute 等、追加の整列条件、手動で起動した別 Secondary スロットからメイン Primary への切替、Secondary の外部 MIDI は継続作業。[DirectX SDK の Control Segments](https://documentation.help/DirectMusic/controlsegments.htm)

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各100件、core ASan／UBSan 99件が成功した。`transport_primary_ref` は入れ子の切替サンプル、旧 Primary の MIDI の打ち切り、参照先の Start／Loop／Marker／Lyric、起動済み Secondary の継続、再生中の文書更新、Panic、callback のメモリ確保・解放がないことを検査した。MIDI の切替は試験用の MIDI sink で照合した。`segment_ref` は切替後だけの WAV と全体の同区間の一致、書き出し取消し時の既存ファイル保全を検査した。
- Release GUI で `Reference Arrangement` の第3拍に `Child Phrase` を Primary として配置して保存した。独立した RIFF 解析で物理・論理時刻が各1536 tick、Play Flags が0、参照先の GUID と相対ファイル名が一致することを確認した。別プロセスで再読込して再演奏し、60 BPM の元 Segment から120 BPM の `Child Phrase` へ切り替わり、切替先の歌詞が表示された。
- 保存後と再読込後の Core Audio callback で、元 Segment の発音、参照先の Start からの発音、参照先から起動した Motif の重なり、自然終了を照合した。各回で144,000 DLS frame を生成し、起動数の超過は0件だった。
- GUI で48 kHz／16-bit stereo WAV を書き出し、元 DLS PCM から独立計算した全384,000 frame と一致した。別プロセスで書き出した切替後の84,000 frame は、全範囲の同区間とバイト単位で一致した。Project と4文書の SHA-256 は再読込と書き出しの後も一致した。入力、callback ログ、照合スクリプトと結果は `local/evidence/r6-primary-ref/` にある。

スピーカー出力の録音・聴取、外部 MIDI 機器での切替と Windows 原版の動的比較は未実施。

後続の Control Secondary については[共有テンポの実装記録](reconstruction-r6-control-ref-2026-11-11.md)を参照。
