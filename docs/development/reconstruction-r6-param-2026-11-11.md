# R6-01 Param Track のカーブ編集・Velocity Tool

`Edit → Insert → Track → Param` で Parameter Control ストリップを追加する。空のストリップをダブルクリックすると、選択中の PChannel に Velocity Tool と最初のカーブを作る。既存のストリップでは対象の行をダブルクリックしてカーブを追加する。`Add Velocity Target (PChannel)` に番号を入力すると、別の PChannel の行を追加できる。カーブはドラッグで移動でき、Properties で開始・終了時刻、両端の値、Shape、Start Mode を指定する。Delete と Undo／Redo は文書の履歴を使う。

## 形式と再生

- **D／L**。`LIST prmt/prol/prpl` と `proh`、`prph`、stride 付き `prcc` に保存する。対象は GUID、stage、PChannel、buffer、object index、parameter index で記述する。編集時はレコードの拡張部、予約値、未知チャンクと他の対象を保持する。破損した Track は理由を表示して保持する。[DirectX SDK の Object Header](https://documentation.help/DirectMusic/dmusioparamcontroltrackobjectheader.htm)・[Curve Info](https://documentation.help/DirectMusic/dmusioparamcontroltrackcurveinfo.htm)
- **L／I**。再生対象は、旧 Windows 側の組み込み Velocity Tool と同じ GUID を持つ、Segment 内 `DMAP/DMTG` の Tool。対象がなければ作成時に追加する。既存の AudioPath がある場合は、その ToolGraph に対象を追記する。Music Time と parameter 0 を使い、0〜1 のゲインで Note On のベロシティを変える。DLS の velocity range と MIDI 出力に同じ値を使い、0 になった音符は送出しない。保存した Sequence のベロシティは保持する。[旧 Windows の Velocity Tool 実装](../../legacy/windows/src/producer/source_tools.cpp)
- **L／I**。Velocity Tool は Linear と Jump を扱う。Jump は旧 Windows 側の組み込み Tool と同じく、時刻幅があれば開始値を終了時刻まで保持する。同時刻の点では終了値を使う。カーブ終了値は次のカーブまで保持する。`Current Value` は同じ対象の直前のカーブ値を開始時刻で評価し、`Neutral Value` は Tool の保存値を使う。Track Groups が重なる音符を対象とし、Mute Track による再割当後の PChannel で Tool を選ぶ。同時刻では Track Position の小さい方を優先する。演奏計画を作る際に計算するので、シーク、ループ、WAV 書き出しで同じ値になる。[旧 Windows の Param 実行試験](../../legacy/windows/tests/producer/param_control_runtime_tests.h)
- **I**。Reference Time 形式、未対応の曲線や対象は保存する。汎用 DMO、COM Tool、外部 AudioPath の探索、MIDI 入力エコーへの適用、Param カーブの clipboard は継続範囲。対象を解決できない場合や対応外のカーブは再生ステータスのツールチップに表示する。

## macOS での確認

Apple M1 Pro／macOS 15.6.1。Debug／Release の CTest 各96件、core ASan／UBSan 95件が成功した。`param_codec` はネイティブ GUID とヘッダー、組み込み Tool の解決、拡張 stride、未知の対象と Reference Time の保持、削除、履歴、不正編集の拒否を検査した。`transport_parameters` は Linear／Jump、Current／Neutral、DLS Region 選択、MIDI の Note On 値、Mute の再割当、グループ、シークとループ、callback 上のメモリ確保・解放がないことを検査した。

- Release GUI で2本の Linear カーブを作成した。第4拍に置いたカーブを第3拍に移動し、Undo／Redo で位置を照合した。独立した RIFF 解析で、0〜1536 tick の 0.25 固定、1536〜3072 tick の 0.25→0.75、PChannel 1 の埋め込み Tool と、元の Sequence のベロシティ100を確認した。別プロセスでカーブの時刻と値を再確認した。
- 保存後と別プロセスでの復元後に再生し、48 kHz の Core Audio callback でベロシティ25、50、75の区間と、50での DLS Region 切替を照合した。各回とも384,000 DLS frame を生成し、終端で無音になった。GUI から全8拍を48 kHz／16-bit stereo WAV へ書き出し、元の DLS PCM と発音ベロシティから独立計算した全384,000 frame の期待値と一致した。保存した Project と素材の SHA-256 は再演奏後も一致した。ログと照合コードは `local/evidence/r6-param/` にある。

スピーカー出力の録音・聴取、Windows 原版の動的比較、Param を使った物理 MIDI 機器での確認は未実施。R6-01 は SegmentRef へ進む。
