# GUI-03 鍵盤試聴と縦横ズーム

2026-11-11。原版DirectMusic Producer 5.3.0.900のSEG-02〜03とSEG-06にある鍵盤、ピッチスクロール、縦横ズーム、横スクロール右端をMac Releaseで照合した。音符位置と長さを原版記録に合わせた合成Segment、PChannel 2の合成DLS、独立したもう1つのSegmentを使った。[鍵盤とPartの観測](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md) · [横ズームの観測](../../legacy/windows/docs/analysis/original-gui/seg-02-03-viewport.md)

この時点のMac合成入力ではMIDI 72と74をC5とD5と表示していた。後続のノート照合で原版の保存値を再確認し、C5をMIDI 60と表示するよう修正した。[ノート操作の照合](reconstruction-gui-note-editing-2026-11-11.md)

## 実装

- 各Sequence Partの鍵盤右に縦ズームとピッチスクロールを置いた。矢印1回で1半音動き、ズーム1段目は11から12論理px／半音に広がる。ピッチスクロールと縦ズームはPartごとに保持し、音符の表示・選択・挿入・ドラッグで同じ鍵盤尺度を使う。
- Timeline右下に横ズームを置いた。新規表示の4/4は96論理px／小節、1段の拡大で120論理px。右端に合わせてズームすると表示範囲の右端を維持する。左に隠れたTimeSigは最初に見える小節に薄く表示する。既存の表示設定に保存された横倍率も読み込む。
- 鍵盤を押すと、そのPartのPChannel・Track Groupと編集カーソル時点のBandの設定から1音を試聴する。試聴専用のレンダラーに、program、bank、pan、volume、transpose、DLS Regionを渡す。既定の試聴はNote Offまで250 msで、余韻が続く。試聴とズームはSegmentの編集履歴に記録しない。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [試聴の準備](../../apps/desktop/src/playback/DlsPlayback.cpp)

## Releaseでの照合

1. 第1PartのD5を選び、上矢印を押した。ピッチスクロール値が43から42へ動き、上端のMIDI pitchは84から85になった。縦ズームでC5とD5の中心間隔は22から24論理pxへ広がり、小節境界とCC行の位置は同じだった。D5の選択色とF11のpitch 74、PChannel 1、開始3648 ticks、長さ959 ticksを確認した。
2. 右下の拡大で小節幅が96から120論理pxになり、左端は0 ticksを保持した。右端へ移動し、縮小すると左端は44,544から40,320 ticksへ移り、右端は20小節の終端61,440 ticksを保った。第15小節の先頭に薄い4/4が出た。
3. 第1Partを展開したまま第2Partも開き、縦倍率をそれぞれ12、10論理px／半音にした。別のSegmentは0 ticksと既定の鍵盤尺度で開いた。元のSegmentへ戻り、続いて別プロセスで開いて、左端40,320 ticks、第1／第2Partの展開、個別の鍵盤位置と縦倍率を照合した。
4. Transport停止中の第2Partの試聴は48 kHz Core Audio callbackでDLS 12,719 frames、peak voices 1だった。第1Partの試聴で非ゼロ出力が12,718 frames増え、DLS counterは同じ値だった。両試聴後の最終callbackは無音で、Primaryの再生位置は0 ticksのままだった。Primary再生中にも、第2Partの試聴でDLSが12,719 frames増え、Primaryの位置は9,175から24,412 ticksへ進んだ。
5. 操作前後の両Segment・Project・DLSの4ファイルが全バイト一致した。表示設定にだけ、横位置、Partの開閉、鍵盤位置、縦倍率が保存された。

Debug／ReleaseのCTest各128件、core ASan／UBSan 127件が成功した。追加した `sequence_key_audition` は、Groupで分けたBand、時刻付きprogram変更、PChannel別pan、移調、空のDLS鍵盤範囲による消音、BandのないPartの合成音を検査する。合成入力、表示設定、callbackログ、独立検査は `local/evidence/gui03-keyboard/` にある。[回帰試験](../../tests/band_monitor_tests.cpp)

試聴は固定長の短い発音。押鍵時間に連動した長さ、ドラッグによる連続打鍵、原版音源との音色比較、音響録音・聴取は未検証。GUI-03ではノート両端の操作・矩形選択・貼付けの回帰と、Tempoの同拍内選択、6/8とGridの照合を続ける。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)
