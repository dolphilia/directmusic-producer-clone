# GUI-04 Music TimeとClock Timeのループ

2026-11-12。原版DirectMusic Producer 5.3.0.900のSEG-12をもとに、LoopタブのRepeat、Infinite、Music TimeのBar・Beat・Grid・Tick、Clock Timeのミリ秒入力を接続した。検証用Projectは、48,384 ticks、Music TimeのStart 3,072 ticks、ループ3,072〜9,984 ticks、Repeat 1、Barlineと、原版記録と同じTempo・TimeSigの変化点を持つ合成入力。各四分音符の位置に短いSequence音を配置した。[原版のLoopタブ・保存値・演奏位置](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md)

## 画面・保存・再生

- Clock TimeをオンにするとMusic Time欄が灰色になり、ミリ秒欄を編集できる。Clock Timeをオフにすると両欄が入れ替わる。ミリ秒欄は小数4桁まで受け付け、`segh` に100 ns単位の整数で保存する。`dwFlags` のClock Timeビットを切り替え、無効側の端点、Music Timeの再生開始位置、トラック、未知のフラグや拡張バイトを保持する。[Segmentヘッダーの仕様](https://learn.microsoft.com/it-it/previous-versions/ms808136%28v%3Dmsdn.10%29) · [Loopの保存処理](../../modules/formats/src/segment_edit.cpp)
- Repeatは初回に加える周回数。Infiniteは `0xffffffff` を保存し、同じ編集セッションで解除すると最後の有限値に戻す。Infiniteのまま再読込した後に解除する場合は0を初期値にする。Resetは現在の方式の端点を0に戻す。逆順の端点はエラーを表示し、直前の設定を保持する。[Loopタブの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)
- Clock Timeの開始位置は `rtPlayStart`、端点は `rtLoopStart` と `rtLoopEnd` を使用する。明示した参照時刻の長さがあればそのフレームで終了する。長さのフラグが無効でClock Timeの終点が指定された混在素材では、原版の3〜5秒の観測に合わせ、終点を演奏全体の終端にも用いる。終点が0ならSegment全体の長さを使う。音楽時刻のイベントを自身のテンポマップから変換し、Clock Timeの境界を出力フレームで判定する。参照時刻で固定した区間は共有テンポで伸縮せず、Transport速度は開始・端点・長さに同じ倍率で適用する。[レンダラー](../../modules/engine/src/renderer.cpp)

## Releaseでの照合

| 操作 | 画面・保存・音声の結果 |
| --- | --- |
| Music Timeの逆順入力 | スピンで開始より前の終点を指定すると拒否された。先行する2回の変更をUndoし、保存したSGPは作業開始前と全バイト一致 |
| Clock Timeをオンにして3000〜5000 msを入力 | `segh` のフラグは2、参照時刻の端点は30,000,000と50,000,000。Music TimeのStartと端点は3,072、3,072、9,984 ticksのまま |
| Play From Startと自然終了 | Music TimeのStartが第2小節の素材で、Clock Timeは0秒から開始。5秒から3秒へ1回折り返し、Elapsedは7.000秒、演奏内Offsetは5.000秒で終了。画面のOffsetは0へ戻り、48 kHzのCore Audio callbackで非ゼロ出力91,542 frames |
| ResetとUndo | Clock Timeの両端点だけが0になった。Undo後のSGPは3000〜5000 ms確定直後と全バイト一致 |
| Music Timeに戻してInfiniteを保存 | フラグは0、Repeatは `0xffffffff`。Music Timeは `2:1:1:0`〜`4:3:1:0`。Clock Time欄は無効で3000／5000 msを表示。Infiniteの解除でRepeat 1に戻ることも確認 |
| InfiniteとStop at Boundary | 8回折り返した後、Barlineで第3小節先頭の6,144 ticksに停止。Elapsed 38.428秒、Offset 4.048秒 |
| Projectを別プロセスで再読込 | Infinite、両方式の端点、Barlineを復元し、再演奏後も第3小節先頭で停止 |

各SGPの `segh` 以外のチャンクは合成入力と全バイト一致した。Clock Timeを有効にしたSGPを別プロセスのRelease版で読み込み、範囲WAVを1パスで書き出した。48 kHzで240,000フレーム、Tempo変更前後の4音は計算値の1フレーム後から非ゼロになった。検証用SGP、callbackの時系列、WAV、独立検査の `check.py` と `audit.json` は `local/evidence/gui04-clock/` にある。

Debug／ReleaseのCTest各129件、core ASan／UBSan 128件が成功した。`segment_settings` は100 nsの端数、両方式の値、未知のフラグと拡張、逆順の拒否、Undoを検査する。`segment_clock_loop` はSequenceとClock Time Waveが混在した入力の折り返し、有限ループの終了、速度変更、単一パスの書き出し、3,751 msの参照時刻による正確な終端を検査する。[保存の回帰試験](../../tests/segment_edit_tests.cpp) · [音声の回帰試験](../../tests/wave_playback_tests.cpp)

原版の比較は、参照時刻の長さが未設定でトラックをMusic Timeで作成した1ケースに基づく。独立した参照時刻の長さと全トラックをClock Timeで作成した素材については、原版の動的観測がない。Macの音響録音・聴取も未実施。GUI-04はSecondaryの複数枠と停止、演奏の収録、Queue・Invalidation・共有時計の検証を継続する。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)
