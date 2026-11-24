# R5 Pattern ピアノロールと Variation 選択表

Style の Pattern／Motif を開くと、選択中の Part がピアノロールに表示される。空白のダブルクリックで音符を追加し、音符をドラッグしてグリッド位置と音高を変える。右端をドラッグすると長さを変更し、Option を押すと tick 単位で調整できる。矩形選択・Shift 選択・Select All・Delete を使える。移動、伸縮、複数削除はそれぞれ一度の Undo で戻せる。

- **D／I**。グリッドは Part の拍子と分割数を使い、試聴と StylePlayer も同じ変換を使う。移動時は元の符号付き offset を保持する。ピアノロールでは相対音高を C major の和声で表示する。音高を変えない編集は元の Music Value を保持し、1オクターブ単位の移動では可能な場合に元のコード度数を保持する。その他の移動では絶対半音変位の小さい Music Value を選ぶ。対応する Play Mode を解決できない音符は Note Properties で数値を編集できる。[DMUS_IO_STYLENOTE](https://learn.microsoft.com/en-us/previous-versions/ms808202%28v%3Dmsdn.10%29)・[MusicToMIDI](https://documentation.help/DirectMusic/idirectmusicperformance8musictomidi.htm)
- **D／L／I**。ピアノロールのフィルターは表示を切り替え、その状態で追加する音符に選択中の Variation を付ける。全表示からの追加は Variation 1 を使う。既存音符の所属は Note Properties の32個のチェックボックスで変更する。別の Variation ページでは Part の32個の和声適合ワードを編集する。長調・短調・その他の度数、スケール位置、和音の種類と行き先を切り替えられる。Any のセルを切り替えると DirectMusic 形式のワードになる。旧形式ワードは生の16進数を保持し、変換は `Use DirectMusic Flags` から明示的に行える。[DMUS_IO_STYLEPART](https://learn.microsoft.com/en-us/previous-versions/ms808203%28v%3Dmsdn.10%29)・[How Music Varies During Playback](https://documentation.help/DirectMusic/howmusicvariesduringplayback.htm)・[旧 Windows の Part Variation 契約](../../legacy/windows/docs/analysis/part-variation-contract.md)
- **L／I**。同じ GUID を参照する Pattern に音符と Variation 適合条件の変更が反映される。`Make Part Unique` で選択した参照を別 GUID へ切り替えた後は独立して編集できる。Note Properties の数値編集、ピアノロール、Variation 選択表は同じ Style 文書と履歴を使う。

## macOS での検証

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各88件、core ASan／UBSan 87件が成功した。`style_piano_roll` は3/8拍子・5分割の符号付きグリッド、対応する Play Mode の音高変換、共有・独立化と Undo／Redo、再読込後に G の和声で演奏した音高と offset を検査した。

- Release GUI で `Quiet` を複製し、共有中に追加した D4 を両方の Part 参照から確認した。独立化後、複製側だけの音符を grid 6 の G4 に移し、384 tick に伸ばした。Undo／Redo で窓が開いたまま編集が戻り、Note Properties の Variation 2 を有効にした。複製側の Variation 1 を無効化し、Variation 2 の Major II を解除した。独立した RIFF 解析で別 GUID、原側の Part の保持、複製側の `0x7ffffffd` と音符の所属 `0x2` を確認した。
- Groove 20／40／60／80 の4小節を StylePlayer で生成した。最初の小節に複製側の G4 が1152 tick から384 tick 入り、第3小節で和声が G に変わり、`Layer Motif` が別 PChannel に重なった。別プロセスで編集した音符のグリッド・音高・長さ・所属を確認し、seed 71 と設定を復元して再生成した。Style、Segment、Project の SHA-256 は再生成・保存前後で一致した。
- 48 kHz の Core Audio callback を初回と再読込後に収集した。G4 の追加区間では、符号付き offset を含む C4 と G4 の DLS 波形の合成ピークが、PCM と Velocity から独立計算した値に一致した。Motif と和声変更後の G のピーク、終端での無音も確認した。証拠は `local/evidence/r5-pattern-roll/`。スピーカー出力の録音・聴取と Windows 原版の動的比較は未実施。

Pattern の Curve／Marker と Chord の鍵盤編集は後続。S4 の最終回帰では、ChordMap と Chord の編集、Band 変更、試聴・個別停止を同じ Project でつなぐ。
