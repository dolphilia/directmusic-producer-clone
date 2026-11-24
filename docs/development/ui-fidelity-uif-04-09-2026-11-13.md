# UIF-04-09 Clock Time 3000〜5000 msの有限ループ

## 原版と比較条件

SEG-12の `loop-34` と `loop-clock-mixed-01`・`08`・`09`・`11` を個別に確認した。原版はRepeat 1でClock Time Loopingを有効にし、Start 3000 ms・End 5000 msを保存した。Music Timeの端点は表示したまま灰色。本文の `segh` はフラグ2、参照時刻の長さ0、端点30000000／50000000（100 ns単位）、Music TimeのStart 3072 ticksと端点を保持する。Play From Startは第1小節内から進み、Offset 4.791秒から3.075秒へ折り返して、Elapsed 7.003秒・画面Offset 0.000秒で自然終了した。原版のSGPと連続撮影ログはこのチェックアウトにない。[原版の本文と5画像](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md#clock-time-の入力と折り返し) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-09/original.sha256)

UIF-04-08でUndo後に保存した2文書Projectを複製し、同じReleaseで照合した。Segment1は20小節・48384 ticks、Start 3072、Music Time端点3072／9984 ticks、Repeat 1。Tempoは120→96.50→120 BPM、拍子は4/4→6/8。原版は96 DPI・本体画像1280×752 px。MacはmacOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、Transport Options表示、Play Cursorオン、速度100%。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-09/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-09/release.sha256)

## 入力、保存、再読込

両幅でClock Timeをオンにし、3000と5000を数値キーで入力してそれぞれTabで確定した。Clock Time欄は有効で、Music Timeの `2:1:1:0`／`4:3:1:0` は灰色のまま見えた。両幅のSegment1はバイト一致し、`segh` だけが変わった。フラグ2と端点を保存し、参照時刻の長さと再生Startは0、Music TimeのStartと端点、Repeat、全トラック、Segment2を保持した。別プロセスでProject Treeから開き、Loop欄の値と有効状態、SegmentタブのStart at `2:1:1:0` を再確認した。無変更再保存のPROと両SGPは再読込前とバイト一致した。[原版・両幅・別起動の画面比較](../../local/evidence/ui-fidelity/UIF-04-09/clock-settings-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-09/observations.json) · [保存照合](../../local/evidence/ui-fidelity/UIF-04-09/resave-check.log)

## 再生と受入

Play From Startは第1小節から始まり、48 kHzのCore Audio callbackの最初の採取でElapsedとOffsetが一致した。3試行とも5秒から3秒へ1回折り返し、その直後に96.50 BPMを確認した。GUIの自然終了は全試行で7.000秒。緑の再生ボタン、編集位置0、画面Offset 0.000秒へ戻った。通常幅と別起動のcallbackは7.000秒・Offset 5.000秒・7607 ticksで自然終了した。狭幅は終了画面の直後に閉じたため、callback診断の最終採取は6.976秒。採取した非無音フレーム数は各44,062。[原版と狭幅の再生画面](../../local/evidence/ui-fidelity/UIF-04-09/clock-playback-comparison.png) · [通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-09/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-09/narrow-series.jsonl) · [別起動のcallback](../../local/evidence/ui-fidelity/UIF-04-09/reopen-series.jsonl) · [保存値と再生時刻の検査](../../local/evidence/ui-fidelity/UIF-04-09/verification.json)

この素材のClock Time入力・保存・別起動・有限ループを現行実装で受入。製品コードの変更はない。原版の自然終了表示との差は3 msで、Macの停止画面には `Loop 1` が残る。浮動Propertiesのタブ、枠、フォーカスの外観にも差がある。参照時刻の長さや全トラックをClock Timeで設定した素材は原版で未観測で、今回の比較は参照時刻の長さ0の混在素材を対象にした。

Release CTest 144件が成功した。文書SMFはClock Time設定前とバイト一致し、S2の範囲WAV・SMFも前回と一致した。対象Segmentの範囲WAVは既存の単一パス出力で240,000フレーム（48 kHz、5秒）。有限ループの演奏はCore Audio callbackで確認した。演奏収録と実音の録音・聴取は未実施。[CTest](../../local/evidence/ui-fidelity/UIF-04-09/ctest-release.log) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-04-09/segment-wav.sha256) · [文書SMF](../../local/evidence/ui-fidelity/UIF-04-09/segment-midi.sha256) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-09/s2.sha256)
