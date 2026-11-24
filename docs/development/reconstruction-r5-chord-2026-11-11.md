# R5 Chord Track の編集と Style 試聴

`Edit → Insert → Track → Chord` で Segment に Chord Track を追加する。空いた拍のダブルクリック、または `Edit → Insert → Insert Chord` でコードを置く。挿入とドラッグはトラックの group に対応する拍子で拍頭へ揃える。既存のコードがある拍への挿入は選択に切り替わり、同じ拍への移動は拒否する。Delete でイベントを除き、Undo で戻せる。最後のイベントを削除しても Track のキーと group は残る。

Properties の Chord タブで名前、拍位置、Silent、SubChord Level 1〜4、ルート、24-bit のコード／スケール、反転点を編集する。音のマスクはルートからの半音間隔で、下位ビットがルート。1個の SubChord を複数 Level が共有している場合、値を変更した Level だけを分離する。Track タブで Key Root、Key Scale、Track Groups を設定する。Style の Part タブでは試聴時に使う SubChord Level を選べる。

## 形式と動作の根拠

- **D／L**。Track は `DMTK / LIST cord` の `crdh` と `crdb` を使用する。既存のレコード長、未知の兄弟チャンクとパディングを保存する。レコードを延長した入力の読み書きと、Level 分離時の SubChord 拡張バイトの複製を確認した。[DirectX 9 SDK の Chord Track List](https://documentation.help/DirectMusic/chordtracklist.htm)・[旧 Windows の Chord 実装](../../legacy/windows/src/producer/chord.cpp)
- **L／I**。拍単位のストリップ、4 Level の編集、共有 SubChord の分離は旧実装と資料を参照した。Mac 版は共通 Properties の数値欄を使用する。旧画面にあった鍵盤クリックでの音の編集は後続。[旧 Chord ストリップの記録](../../legacy/windows/docs/analysis/ui-chord-timeline-2026-10-10.md)・[旧コードとスケール編集の記録](../../legacy/windows/docs/analysis/ui-chord-scale-2026-10-10.md)
- **D／I**。固定、Key／Chord 相対、Melodic、Pedalpoint、Normal Chord と Always Play 系を MIDI 音高へ変換する。ノートの signed offset は物理発音時刻に適用し、和声は offset 前のグリッドから選ぶ。通常のコードモードで該当する和音の構成音がないときは発音を省く。相対モードは Silent の区間で休符になり、固定モードの音高は維持する。[DirectX 9 SDK の Play Mode](https://documentation.help/DirectMusic/dmusplaymodeflags.htm)・[Music Value のビット配置](https://learn.microsoft.com/en-us/previous-versions/ms808226%28v%3Dmsdn.10%29)・[MusicToMIDI](https://documentation.help/DirectMusic/idirectmusicperformance8musictomidi.htm)
- **I**。試聴の起点は停止中の Primary のカーソル、演奏中は再生位置、境界予約時は次の拍／小節の見込み位置とする。Group 1 に属する Chord Track のうち Track Position が最小のものを使う。試聴の発音計画は開始要求時に確定し、試聴内のコード変化を反映する。冒頭にコードがない区間には C major を使い、固定 Key 系は Track の Key Root を参照する。該当する Chord Track がない場合、キーも C major を使う。
- **I**。相対の線形値はルートの pitch class を加え、パック値はオクターブとルートの両方を使う。オクターブの上位2値を負の pickup として扱い、1オクターブだけ定義したスケールは2オクターブに反復する。Always Play の fallback ではコード段とスケール段を合算する。原版の詳細な変換順と、反転点に基づく再配置は今後照合する。

## macOS での確認

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各82件、JUCE なしの ASan／UBSan 81件が成功した。

- `chord_codec` は group 別の拍子、ネイティブの位置と UTF-16 名、未知データ、Undo／Redo、衝突と文字数の拒否、最後のコード削除後の空 Track を検査した。
- `style_preview_harmony` は SubChord Level 2 の切替、signed offset 付きノートが論理位置のコードを使うこと、Silent と固定ノートの組合せを検査した。48 kHz のオフライン描画で、音高64と68が別の DLS Region を選ぶことを波形で照合した。
- Release GUI で空 Track を追加し、2件のコードを置いた。2件目を `2:1:0` へドラッグし、Delete／Undo で復元した。先頭のコード名を `maj`、Level 1 の Chord Root と Scale Root を7にして Project を保存した。別プロセスで名前、位置、ルートを復元し、独立した RIFF 解析で元の Level 2〜4 が残り、2件目も指定位置にあることを確認した。
- 同じ Pattern の発音を MacBook Pro のスピーカー向け Core Audio callback で比較した。DLS の鍵盤範囲を MIDI 60 と67に限定し、別の振幅の PCM を割り当てた。C でピーク `0.0269951`、G で `0.0741122`、再読込後の G で `0.0741122`。3件とも PCM と Band 設定からの独立計算に一致し、Style と DLS のファイルは保存前後で SHA-256 が一致した。証拠は `local/evidence/r5-chord/`。録音・聴取と Windows 原版の動的比較は未実施。

ChordMap の節点・接続、SignPost、和声による Variation 適合判定、StylePlayer の生成と再現可能な保存は継続する。試聴中の Primary ループ・テンポ変更や編集中の和声へ追従する共有時計も後続とする。
