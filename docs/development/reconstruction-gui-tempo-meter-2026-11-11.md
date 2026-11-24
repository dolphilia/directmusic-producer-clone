# GUI-03 TempoとTimeSig

2026-11-11。DirectMusic Producer 5.3.0.900のSEG-09で観測された、同じ拍のTempo切替と第4小節の拍子変更をMac Releaseで照合した。新規の合成Segmentには第1小節の4/4、PChannel 1の4音、PBendとExpressionを入れた。Tempoと第4小節のTimeSigは編集操作で作成した。[原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md)

## 原版と照合した操作

- Tempo Trackを追加するまで、停止中のCurrent Tempoは空欄。Add Track(s)でTempo Trackを追加すると全32グループのトラックに120 BPMが入り、Current Tempoにも表示された。Tempo行は1拍を単位に選択し、空の拍のPropertiesでは入力欄が無効になる。空セルからのInsertとダブルクリックの初期値は120 BPM。
- 第2小節の第3拍に挿入した値をTabで96.50 BPMに確定した。隣の拍に120 BPMを挿入し、Tickを300にしてBeatの減算ボタンで第3拍へ移した。第3拍の黒いセルに斜体で1件だけ表示され、Cycle Temposで `2:3:300` の120.00から `2:3:0` の96.50へ切り替わった。96.50のラベルを残したままルーラーで同じ拍のTick 192と384を指定すると、停止中のCurrent Tempoはそれぞれ96.50と120.00になった。Deleteで選択中の96.50だけを消し、Undoで復元した。[原版のCycleとルーラー](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#同じ拍の異なる-tick-と-cycle-tempos)
- TimeSig行は小節全体を選択する。第4小節に初期値4/4を挿入し、F11の音符ボタンからChange Time Signatureを開いた。6/8と3分割をOKでまとめて適用すると、第4小節の開始は9,216 ticksに留まり、4/4が150論理pxの倍率で6/8は約112.5論理pxになった。ピアノロールと2つのCCレーンも同じ拍・グリッド位置に切り替わった。ダイアログを開き直して5/8を入力し、Cancelした後のSGPは6/8確定直後と全バイト一致した。[原版の6/8と取消し](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#time-sig-とグリッド)

## 保存と演奏

独立RIFF検査で、Tempoの `tetr` とTimeSigの `tims` を読み取った。拍子を6/8・3分割にするまでの操作でSequenceの4音と2曲線は元の保存値を保った。次に第4小節の第1拍でGrid Snapを使い、3分割と5分割のそれぞれでMIDI 67のノートを挿入した。両方の音楽データの差分は、挿入した1音と拍子の分割数だった。

| 保存したイベント | Tick | 値 |
| --- | ---: | --- |
| Tempo、グループ `0xffffffff` | 0、4,608、4,908 | 120.00、96.50、120.00 BPM |
| TimeSig、グループ `0x00000001` | 0、9,216 | 4/4・4分割、6/8・3分割 |
| 3分割で挿入したノート | 9,344 | `4:1:2:0`、長さ127 ticks、offset 0 |
| 5分割で挿入したノート | 9,369 | `4:1:3:0`、長さ76 ticks、offset 0 |

5分割のProjectを別プロセスで開き、第4小節の6/8と追加ノートの表示を復元した。再起動後の分割数は保存データで照合した。Play From Startで6/8区間を通過し、48 kHzのCore Audio callbackで非ゼロ出力18,141 frames、最大振幅0.0750を記録した。Stopで停止状態に戻った。

保存したSegmentとProjectをRelease版で再読込し、0〜10,000 ticksを48 kHzのWAVに書き出した。保存されたBPMから算出した時刻と、PCMの最初の非ゼロフレームを独立に照合した。

| 発音の位置 | 計算したフレーム | 最初の非ゼロフレーム |
| --- | ---: | ---: |
| 4,608 ticks、96.50 BPMへの切替 | 144,000 | 144,001 |
| 4,908 ticks、同じ拍で120.00 BPMへ復帰 | 155,658 | 155,659 |
| 9,344 ticks、6/8・3分割で挿入 | 294,283 | 294,284 |
| 9,369 ticks、6/8・5分割で挿入 | 295,064 | 295,065 |
| 9,472 ticks、6/8側の既存音符 | 298,283 | 298,285 |

Debug／ReleaseのCTest各128件、core ASan／UBSan 127件が成功した。`meter_map` は同拍の別tick、同一tickの重複編集を拒否した後のバイト一致、6/8の境界、後順位のTimeSig Trackが自身の拍子を使うことを検査する。入力の生成コード、操作段階のSGP、独立検査の `check.py` と `audit.json`、callback、WAV、CTestのログは `local/evidence/gui03-timing/` にある。[回帰試験](../../tests/segment_edit_tests.cpp)

## 実装判断と残る照合

- Cycleで表示中のイベントは編集中の選択として保持し、再読込時は拍内で最も早いイベントを表示する。横スクロール左端に補うTempo・TimeSigは、Macではその位置に先行する最新値とした。原版は手動スクロール時に薄い96.50と4/4を表示し、同じ位置のTransportと小節幅は120.00と6/8だった。原版の薄いラベルの選定条件は未確定。[原版のスクロール観測](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md#スクロール境界と保存) · [Timeline実装](../../apps/desktop/src/editors/Timeline.cpp)
- TimeSigの分割候補は数値で表示し、SequenceとCCはTrack Groupの拍子から境界を求める。グリッド間隔が5論理px未満では拍線を表示し、細分線の描画を省く。5分割のSnapはこの倍率でも有効。Insertキーの実機入力、原版の値域・複数TimeSigグループの優先順位、音響録音・聴取は未検証。[Properties実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [TimeSigダイアログ](../../apps/desktop/src/editors/SegmentCreation.cpp)

次はGUI-04でPlay Cursorの横追従とElapsed／Offset、Clock TimeとMusic Timeのループ切替を照合する。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)
