# GUI-04 Transportの位置表示と停止

2026-11-12。原版DirectMusic Producer 5.3.0.900のSEG-11とSEG-12から、先頭／現在位置からの再生、Play Cursor、Elapsed／Offset、有限ループ、即時／境界停止をMac Releaseで照合した。合成Projectには原版の記録と同じ48,384 ticks、Start 3,072 ticks、ループ3,072〜9,984 ticks、Repeat 1、Barline、同じTempo・TimeSigの変化点を設定し、各四分音符の位置に短いSequence音を入れた。[原版の再生・停止](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md) · [原版のループと境界](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md)

## 実装

- 停止中の2つのボタンはPlay From StartとPlay。再生中は同じ位置でStop ImmediatelyとStop at Boundaryに変わる。Play From StartはSegmentに保存したStartを使い、Playは編集中の位置を使う。右の停止ボタンは演奏中のSegmentに保存したPerformance Boundaryを使う。Grid、Beat、Barlineでは拍子の境界を使い、Segment Endは有限反復が終わった後の曲末で停止する。個別のBeat／Barボタンも使える。[Transport操作](../../apps/desktop/src/Main.cpp) · [Segmentの境界解決](../../apps/desktop/src/playback/SegmentPlayback.cpp)
- オーディオ処理からElapsed、Offset、曲中のtick、停止理由を同じ更新で渡す。Elapsedは再生したフレームから求め、ループの前後で進み続ける。Offsetは曲頭からの時刻で、テンポマップとループ位置を反映する。速度を変えてもOffsetは譜面上の時刻、Elapsedは実際に進んだ秒数。カウントイン中と停止後の残響ではElapsedを加算しない。[レンダラー](../../modules/engine/src/renderer.cpp)
- Play Cursorオンでは、表示中のPrimaryの赤い位置線が右端の手前で横追従する。自然終了ではElapsedを残し、位置線と表示範囲は先頭へ戻る。手動停止では停止位置を次回のPlayに使う。追従オフでは編集カーソルを動かせ、オーディオ処理はそのまま進む。停止中の手動スクロールは編集カーソルとOffsetを保持する。[Timeline](../../apps/desktop/src/editors/Timeline.cpp)

## Releaseでの照合

| 操作 | 画面とCore Audio callback |
| --- | --- |
| 停止中からPlay From Start | 編集位置1.250秒を表示している状態から、保存済みの第2小節で開始。最初のcallback採取値はElapsed 0.096秒、Offset 2.096秒 |
| 有限ループと横追従 | 96.50 BPMを両周で通過。1回の折り返しでOffsetが218,283フレーム分戻り、Elapsedは進んだ。表示範囲の左端は途中で0から8,790 ticksへ移動 |
| 自然終了 | Elapsed 34.095秒を保持し、Offsetと横スクロールが0へ復帰。演奏の終端は48,384 ticks、曲中時刻31.548秒 |
| Play Cursorをオフにして同じ再生 | 編集位置と表示範囲を保持したまま曲末まで進んだ。オン・オフとも48 kHzのcallbackで非ゼロ出力434,064 frames |
| 追従オフで現在位置からPlay | 3,264 ticksから再生し、矢印キーで編集位置を3,456 ticksへ移した。Offset表示は2.250秒に固定され、callbackの発音は続いた。オンに戻すと現在の演奏位置と横追従を復元 |
| Stop at Boundary | 保存済みのBarlineを使い、第8小節先頭の18,432 ticksで停止。Elapsed 14.470秒、Offset 12.048秒。続くPlayは同じ位置から再開 |
| Stop Immediately | 26,477 ticksで停止。Elapsed 5.237秒、Offset 17.285秒。横スクロールだけ先頭に戻しても両時刻は一致 |

合成ProjectとSGPのハッシュは操作前後で一致した。テンポマップから独立に計算した開始、ループの長さ、自然終了、Barline停止のフレームとcallbackの採取値が一致した。合成入力、`series.jsonl`、`series-operations.jsonl`、照合コードと `audit.json` は `local/evidence/gui04-transport/` にある。

Debug／ReleaseのCTest各128件、core ASan／UBSan 127件が成功した。`transport_loop`、`transport_boundary`、`transport_publication`、`transport_metronome`でループ中の経過時間、5分割のGrid停止、Segment End、速度変更、カウントイン、停止後の位置保持を検査した。[回帰試験](../../tests/transport_tests.cpp)

## 実装判断と残る照合

- 追従オフで自然終了した場合、Mac版は編集位置を保持する。原版の撮影では追従オフのままの自然終了は確認されていない。原版には手動停止後の再開が反応しない試行があり、Mac版は停止位置から再開する。追従オフ中のルーラークリックは今回のGUI検証では成立せず、矢印キーで編集位置の変更を確認した。[原版の追従オフと再開の観測](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md)
- Clock Timeループと両時間方式の保存、InfiniteのGUI照合、Secondaryの複数枠と停止、演奏を収録する書き出し、Queue・Invalidation・共有時計は後続。音響録音・聴取は未検証。[GUI-04の受入条件](../plans/original-gui-fidelity-plan.md)
