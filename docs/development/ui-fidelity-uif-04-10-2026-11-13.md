# UIF-04-10 InfiniteとBarline停止

## 原版と比較条件

SEG-12のInfinite、Barline、停止要求、別プロセス復元を示す11画像を確認した。原版はClock Timeをオフにし、Infiniteをオンにした直後の灰色のRepeat欄に1が残った。Barlineを保存して複数回折り返し、Stop at Boundaryの後も第2小節内を進み、第3小節先頭で停止した。撮影時の停止表示はElapsed 33.837秒・Offset 4.046秒。別起動時はInfiniteがオン、Repeat欄は空欄、Clock Timeの3000／5000 msは灰色、Music Timeは `2:1:1:0`／`4:3:1:0`、Start at `2:1:1:0`、BoundaryはBarline。本文の保存Repeatは `0xFFFFFFFF`。原版のSGPと連続撮影ログはこのチェックアウトにない。[原版のInfiniteとBarline停止](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md#infinite-と-barline-停止) · [原版の別起動](../../legacy/windows/docs/analysis/original-gui/seg-12-loop-boundary.md#保存別プロセスでの復元) · [11画像](../../local/evidence/ui-fidelity/UIF-04-10/original-contact.png) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-10/original.sha256)

UIF-04-09でClock Time 3000／5000 msを保存した2文書Projectを複製した。Segment1は20小節・48384 ticks、Music TimeのStart 3072と端点3072／9984 ticks、120→96.50→120 BPM、4/4→6/8。原版は96 DPI・本体画像1280×752 px。MacはmacOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt、子窓最大化、Play Cursorオン、速度100%。Macの再生画面はTransport Optionsを閉じた状態で照合した。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-10/input.sha256)

## 設定、保存、再読込

両幅でClock TimeをオフにしてInfiniteをオンにすると、灰色のRepeat欄に1が残り、Music Time欄が有効になった。BoundaryをBarlineにして保存した。両幅のSegment1はバイト一致し、変更は `segh` のRepeat、境界ビット、Clock Timeフラグ。Repeat `0xFFFFFFFF`、Barlineビット `0x2000` を保存し、Start at、両方式の端点、全トラックとSegment2を保持した。別起動でTreeから開き、Segment・Loop・Boundaryを照合した。無変更再保存のPRO・SGPはバイト一致した。[Infiniteの設定画面](../../local/evidence/ui-fidelity/UIF-04-10/main-infinite.jpg) · [別起動のBoundary](../../local/evidence/ui-fidelity/UIF-04-10/reopen-boundary.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-10/observations.json) · [保存の照合](../../local/evidence/ui-fidelity/UIF-04-10/resave-check.log)

修正前のMacでは、別起動時の灰色のRepeat欄に0が出た。有限値が記憶されていない状態を明示的に管理し、Infinite中は欄を空欄にした。修正版を別プロセスで開くと空欄になり、Infiniteを解除すると有効なRepeat 0、Undoすると空欄のInfiniteに戻った。修正版で無変更再保存したPRO・SGPも一致した。[原版・修正前・修正後](../../local/evidence/ui-fidelity/UIF-04-10/reopen-repeat-comparison.png) · [修正版の操作記録](../../local/evidence/ui-fidelity/UIF-04-10/final-observations.json) · [修正版の再保存](../../local/evidence/ui-fidelity/UIF-04-10/final-resave-check.log)

## 再生と受入

いずれも第2小節から再生し、複数回折り返した。第2小節内で右のStop at Boundaryを押し、停止ボタンが出たまま第2小節内を進むことを確認した。48 kHzのCore Audio callbackでは全試行が6144 ticks（第3小節先頭）、Offset 4.0475625秒で停止し、画面の位置線もその位置を保持した。停止後のcallbackで出力のピークが0になった。通常幅は原版の採取時刻に近い7回目を選び、狭幅と別起動では早い周回で同じ境界を照合した。[原版と通常幅の再生画面](../../local/evidence/ui-fidelity/UIF-04-10/barline-stop-comparison.png) · [保存値と時刻の検査](../../local/evidence/ui-fidelity/UIF-04-10/verification.json)

| 試行 | 折り返し | 停止時のElapsed | 非無音フレーム |
| --- | ---: | ---: | ---: |
| 1280 pt | 7 | 33.880500秒 | 293,496 |
| 900 pt | 3 | 15.690250秒 | 146,748 |
| 別起動 | 2 | 11.1426875秒 | 110,061 |
| 表示修正後の別起動 | 2 | 11.1426875秒 | 110,061 |

InfiniteとBarline停止を受入。Macの画面はOffset 4.047秒で原版と1 ms差があり、停止後に `Loop` と折り返し回数を表示する。PropertiesのBoundary欄とタブ、停止ボタンの外観にも差が残る。Releaseのビルド・CTest 144件と候補ZIPの展開照合に成功した。Segment1の文書SMFとS2の範囲WAV・SMFは前回とバイト一致。演奏収録と実音の録音・聴取は未実施。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-10/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-10/narrow-series.jsonl) · [修正後のcallback](../../local/evidence/ui-fidelity/UIF-04-10/final-series.jsonl) · [CTest](../../local/evidence/ui-fidelity/UIF-04-10/ctest-release.log) · [文書SMF](../../local/evidence/ui-fidelity/UIF-04-10/segment-midi.sha256) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-10/s2-final.sha256) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-04-10/release.sha256)
