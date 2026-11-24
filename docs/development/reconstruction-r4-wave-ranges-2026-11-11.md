# R4 Wave イベントの音量・ピッチ範囲

Wave Track 窓を開き、イベントの `Volume Range (0.01 dB)` と `Pitch Range (cents)` を `Apply Placement` で保存する。0は固定値、1〜65,535は基準値に対する乱数の幅。変更は1回の Undo／Redo で扱う。

## 形式と再生

- **D／L**。SDK の `waih` のオフセット64・66に `wVolumeRange` と `wPitchRange` を保持する。両方が0の短いヘッダーはそのまま保存する。範囲を追加するときは68バイトまで拡張し、既存の68バイト以降の拡張、pad、論理時刻、参照、ループ、基準音量・ピッチを保持する。旧 Windows の配置編集も対象フィールドだけを変更していた。[Microsoft DirectMusic SDK](https://learn.microsoft.com/it-it/previous-versions/ms808216%28v%3Dmsdn.10%29)・[旧 Windows の Wave Track](../../legacy/windows/src/producer/wave_track.cpp)
- **I**。各イベントに対して正負対称の整数範囲から音量とピッチを別々に選ぶ。イベント音量の上限は0 dBで、その後に Part と Track の音量を加える。ピッチの結果は既存の内部再生範囲である±12,000 centsに収める。再生計画を作る際に値を決め、同じ再生のループ、Variation 切替、再生中の計画更新と WAV に引き継ぐ。次の再生では新しい seed を使う。選ばれた値は一時的な再生状態で、文書には範囲と基準値を保存する。
- **I**。Primary、手動 Secondary、Transition と Container／Script の alias 試聴は起動単位で seed を持つ。SegmentRef は親の seed と対象 Segment の識別子を使う。書き出しは要求時点の再生選択を保持し、停止中は次の選択をプレビューして履歴を進めない。Script が書き出し中に起動する Segment は書き出し内の起動順から seed を決める。

## macOS での確認

- Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各116件、core ASan／UBSan 115件が成功した。`wave_randomization` は64バイトヘッダー、追記と未知バイト、Undo／Redo、再読込、再生ごとの範囲と固定 seed、WAV の全サンプルを検査した。
- Release GUI で基準−12 dB、0 centsの Wave に幅500と700を指定し、Undo／Redo、Project 保存と別プロセスでの復元を確認した。保存前後の RIFF は2つの範囲フィールドだけが変化した。再生開始後に Segment をループし、Auto と手動 Variation 1で書き出した WAV は全バイト一致した。停止後の再演奏、別プロセスでの復元後の演奏と書き出しも確認した。
- 48 kHz の8秒の WAV 3本をソース PCM と照合した。初回は−15.45 dB／+185 cents、再演奏は−10.50 dB／−330 cents、復元後は−11.10 dB／+174 cents。各384,000フレームの最大 int16 誤差は1だった。実 Core Audio callback のピークはそれぞれの計算値と `0.00001` 以内で一致し、停止後のピークは0だった。検証 Project、WAV、callback の JSON、独立照合は `local/evidence/r4-wave-ranges/` にある。スピーカー出力の音響録音・聴取は未実施。
