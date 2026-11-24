# VSEG-05 和声・StyleとMarker／Lyric／Muteの途中記録

2026-11-24（日本時間）。縦型でChordMap参照と埋め込みPatternを列に表示し、既存のPropertiesとPattern子ウィンドウへの入口をつないだ。Markerは同じ列の左右にPlayとEnterを分け、Muteは対象PChannelごとの列にした。Tempo・TimeSig・Band、Chord・SignPost・Command、Style、Marker・Lyricのイベント移動では、横型と同じ移動先の拍・小節計算と履歴を使う。

## 900 ptの通常Release

`Vertical Cues.pro` は4/4の1小節、同じ0 tickにあるPlayとEnter、PChannel 2の四分音符ごとの検査音、PChannel 2を表示する空のMute Trackを含む。候補 `Timed.app` を `View.settings` で起動した。候補のハッシュと通常Releaseのビルドログ、CTest 157件の結果は `local/evidence/vertical-segment/VSEG-05/` の `timed-binary.sha256`、`timed-build.log`、`timed-ctest.log` にある。

1. Playのラベルを上へドラッグし、Escで取り消した。保存物は入力と全バイト一致した。
2. Playを上へ58 ptドラッグして第2拍に移した。保存したPlayは768 tick、Enterは0 tickだった。
3. PChannel 2のMute列で第2拍をクリックした。保存したルートは768 tickで消音、1,536 tickで復帰した。横型へ切り替えてUndoするとMuteだけが戻り、Redoで回復した。縦型へ戻して別プロセスで再読込し、両MarkerとMuteの保存値を確認した。

`input/` に素材、`cues.cpp` に素材生成と保存値の照合、`verify-cues.py` に実際の操作、`cues.log` に結果、`cues-900/` に画面と保存したProjectがある。この試行ではGUIと保存物を照合した。マーカーを使った境界再生とMuteの音声は追試する。

## 内蔵Patternの子ウィンドウと再演奏

900 ptの `VSEG-04/Shared.app` で、[内蔵Patternの既存受入](reconstruction-gui-embedded-pattern-2026-11-12.md) の `Embedded Pattern Study.pro` を複製した。`Author.sgp` の縦型Pattern列をダブルクリックし、子エディターで既存Partの音符を1件複製した。保存した親Segmentには同じPart、PChannel 1、Grid 1、長さ192 ticksの音が2件あった。Windowメニューで縦型の親に復帰し、横型へ切り替えてUndoすると親のSGPは入力と全バイト一致した。Redoと別プロセスでの再読込で2件を復元した。

別プロセスの縦型から `Author` を先頭再生し、6,144 tickで自然終了した。48 kHzのCore Audio callbackの診断でDLS 12,000 framesと非ゼロ出力を確認した。`local/evidence/vertical-segment/VSEG-05/` の `pattern-input/`、`read-pattern.cpp`、`verify-pattern.py`、`pattern-900/`、`pattern-play-900/` とログに、入力・操作・保存物・画面と診断を置いた。[候補とCTest](macos-vertical-segment-04-2026-11-24.md)

## 外部Styleでの和声生成

1280 ptの `VSEG-04/TempoCycle.app` で、`External-before.pro` の外部Style・Chordmap参照を持つSegmentを縦型で開いた。下から第1小節にChordmap1とRelative Style、第2小節にSignpost `^F` が表示された。Editメニューの `Compose Chords...` からseed 0で確定すると、初期のDbMがC、F、Gに置き換わった。独立RIFF読取で開始は0／2,304／3,072 tickだった。横型でUndo／Redoすると生成前後のSGPと全バイト一致した。別起動の縦型で既存参照から再演奏し、6,144 tickの自然終了と48 kHzのCore Audio callbackのDLS 24,000 framesを確認した。

`external-harmony-input/`、`verify-external-harmony.py`、`external-harmony.log` と `external-harmony-1280/` に操作、保存結果・診断と画面がある。[素材の出自](reconstruction-gui-compose-chords-2026-11-12.md) · [候補とCTest](macos-vertical-segment-04-2026-11-24.md)

## LyricとMuteの再演奏

900 ptの `VSEG-06/EchoClockVerified.app` で、PChannel 2の検査音とLyric `Arrival` のある合成Projectを使った。Lyricを第2拍から第3拍へ移すと、横型で使う拍単位の処理で論理時刻と物理時刻が1,536 tickになった。Muteは第2拍に追加し、第3拍で復帰させた。横型の2回のUndo／Redoは編集前後のSGPと全バイト一致した。縦型での別起動と再演奏で `Arrival` が1,536 tickに届いた。

Standard Stereoの範囲WAVでは、0〜23,999 frameが編集前と全バイト一致した。第2拍先頭の5,000 framesでint16のRMSが378.833から4.561に低下した。第3・第4拍の同区間ではRMS差が各1未満だった。Muteの有無による音源の減衰成分の差は第3拍以後にも残った。`lyrics.cpp`、`lyrics-input/`、`verify-lyrics.py`、`lyrics.log` と `lyrics-900/` に入力・画面・診断・WAVを置いた。[候補とCTest](macos-vertical-segment-06-2026-11-24.md)

## Markerの範囲・Clipboardと境界再生

縦型のPlay／Enterの各レーンから、同じTrack Groupの横型と共通のMarkerメニューを開く。メニューを開く間は縦ルーラーで選んだ範囲を保持する。900 ptで768〜2,304 tickを選んでPlay側の `Mark Range` → `Beats` を実行すると、Playの768／1,536 tickだけが追加された。この範囲をコピーし1,536 tickへ貼り付けるとPlayの2,304 tickが追加された。Enterは0 tickを保持した。横型のUndo／Redoで前後のSGPに全バイト一致し、縦型の別起動で保存を確認した。

1280 ptの別素材では、Group 1の `Next Play Marker` を使った手動Transitionを縦型から要求した。Segment1の2,785 tickで待機を確認し、Segment2のEnterに対応する `Destination entry` が768 tickで発行された。到達後の1,052 tickで鍵盤追従の下端と再生位置が一致し、DLSの発音とPanic後の無音を確認した。`verify-marker-range.py`、`marker-range-900/`、`marker-boundary-input/`、`verify-marker-boundary.py` と `marker-boundary-1280/` に設定、保存物、画像と診断を置いた。[境界素材の出自](reconstruction-gui-marker-mute-2026-11-12.md)

同じ候補の900 ptで、WGUI-17-01の内蔵Pattern Variationの素材を縦型で別起動し、通常の先頭再生を自然終了まで収録した。SMFは既存の横型 `Variation-Embedded.mid` と全バイト一致し、SHA-256は `fb6b72ed6f6a53d30c53bc2dfec790d8972ff02de092e412878deb9877dc50c3` だった。`variation-input/`、`verify-variation-play.py`、`variation-play.log` と `variation-vertical/` に入力、設定、診断と演奏SMFがある。ChordMap・外部Styleの参照値を変更する追試には `external-harmony-input/` と縦型各列のPropertiesを使う。[Variationの比較元](wgui-17-01-2026-11-21.md#s1s6と演奏出力)
