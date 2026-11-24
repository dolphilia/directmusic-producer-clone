# UIF-04-08 Music Timeの逆順端点入力とUndo

## 原版と比較条件

SEG-12の `loop-21`・`22`・`28` を個別に確認した。Loop Start `2:1:1:0`・End `4:3:1:0` からEnd Barを1に入力してTabを押すと、Endは `1:3:1:0`、Startは `1:2:4:191` になり、End Beatにフォーカスが移った。4/4・1拍4グリッドの画面から換算した端点は1535／1536 ticks。本文の保存値は1727／1536 clocksで、Startに192 ticksの差がある。原版では逆順の保存物を再生せず、TimelineでUndoして元の端点へ戻した。別プロセスでの再表示は未観測で、元のSGPはこのチェックアウトにない。[原版の操作と保存記録](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md#始点より前の終点を入れる) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-08/original.sha256)

UIF-04-07の20小節・Start at 3072・Repeat 1・端点3072／9984 ticksのProjectを複製した。原版は96 DPI。MacはmacOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、浮動Propertiesは391×227 pt。修正前のReleaseで入力を再現した後、修正版を両幅で試した。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-08/input.sha256) · [修正前のRelease](../../local/evidence/ui-fidelity/UIF-04-08/prior-release.sha256)

## 入力、保存、Undo

修正前はEnd Barを1にすると1536／1537 ticksに補正され、End Tickが1に変わった。修正版は、入力したEndがStart以前にあるとき、Endを保ってStartを1 tick前へ移す。Segment先頭の0を指定する場合は0／1 tickに補正する。今回の両幅ではTab後にStart `1:2:4:191`・End `1:3:1:0` を表示し、警告を出さずEnd Beatへフォーカスを移した。MacのSGPは画面と同じ1535／1536 ticksを保存した。[原版・修正前・修正後の比較](../../local/evidence/ui-fidelity/UIF-04-08/loop-commit-comparison.png) · [端点の補正](../../apps/desktop/src/editors/ProducerProperties.cpp) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-08/observations.json)

両幅でTimelineへ戻りCommand+Zを1回押すと、3072／9984 ticksに戻った。再保存したSegment1は入力とバイト一致した。補正直後とUndo後のProjectをそれぞれ別プロセスで開き、Loop欄の再表示と無変更再保存のPRO・SGPの一致を確認した。`segh` の比較では補正時もStart at 3072・Repeat 1とトラックを保持した。UIF-03-62の対照ではEndを0に入力し、0／1 tickを保存する結果を確認した。[Undoと別起動の比較](../../local/evidence/ui-fidelity/UIF-04-08/loop-undo-comparison.png) · [補正後の再保存](../../local/evidence/ui-fidelity/UIF-04-08/resave-committed.log) · [Undo後の再保存](../../local/evidence/ui-fidelity/UIF-04-08/resave-undo.log) · [先頭を指定した対照](../../local/evidence/ui-fidelity/UIF-04-08/origin-zero-committed.jpg)

## 逆順の保存物との互換性

別の作業コピーに原版の記録値1727／1536 ticksを入れた。修正前は読み込み時に `Invalid playback settings` が出た。修正版は値を保持して開き、Propertiesではその値に対応する `1:3:1:191`／`1:3:1:0` を表示した。無変更再保存もバイト一致した。再生時はStatus Barの通知で理由を示し、Music Timeループを省略して保存Startの第2小節から1回再生する。これは原版の再生観測がない条件へのMac側の扱い。[修正前の警告](../../local/evidence/ui-fidelity/UIF-04-08/original-order-before-warning.jpg) · [修正後のProperties](../../local/evidence/ui-fidelity/UIF-04-08/original-order-properties.jpg) · [再保存の照合](../../local/evidence/ui-fidelity/UIF-04-08/resave-original-order.log) · [再生準備](../../apps/desktop/src/playback/SegmentPlayback.cpp)

48 kHzのCore Audio callbackで、逆順の対照は折り返し0回、29.5475625秒、非無音36,687フレームで自然終了した。Undo後は1回折り返し、34.095125秒、非無音73,374フレームで終了した。両方とも終端48384 ticks。1535／1536 ticksに補正した素材のStart atはループ区間より後にあり、今回その素材の実演奏は試していない。[逆順のcallback](../../local/evidence/ui-fidelity/UIF-04-08/original-order-series.jsonl) · [Undo後のcallback](../../local/evidence/ui-fidelity/UIF-04-08/undo-final-series.jsonl) · [保存値と再生の照合](../../local/evidence/ui-fidelity/UIF-04-08/verification.json)

## 受入と残差

Tab確定後の端点表示とUndoを修正して受入。原版の画面と保存値の不一致は記録に残した。既存の `segment_clock_loop` に逆順値の読み込みと単一再生の検査を追加し、Release CTest 144件が成功した。候補ZIPの展開と実行ファイルの一致、Segment1の文書SMFとS2の範囲WAV・文書SMFのバイト一致も確認した。音響録音・聴取は未実施。[CTest](../../local/evidence/ui-fidelity/UIF-04-08/ctest-release.log) · [Segment1のSMF](../../local/evidence/ui-fidelity/UIF-04-08/segment-midi.sha256) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-08/s2.sha256) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-08/release.sha256)
