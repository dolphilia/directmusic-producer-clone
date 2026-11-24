# UIF-04-04 Play Cursor解除中の先頭再生と編集位置

## 原版と比較条件

SEG-11の `play-17-cursor-off` は追従を解除した停止中の画面。`play-cursor-off-01` と約3.8秒後の `play-cursor-off-03` は停止ボタンを表示し、位置線は第1小節先頭、Elapsedは直前の停止値25.957秒、Offsetは0.000秒で一致した。再生中に第2小節後半のルーラーをクリックした `play-18-off-ruler-move` と続く `play-19-off-fixed` では、その位置線とElapsed 9.760秒・Offset 3.547秒を保持した。比較には公開本文と5画像を使用した。本文が参照する撮影ログはこのチェックアウトにない。[原版のPlay Cursor解除](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md#play-cursor-を解除したまま編集位置を動かす) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-04/original.sha256)

UIF-04-03の2文書Projectを複製し、同じReleaseで照合した。Segment1は20小節・48384 ticks・Start 0・Repeat 0、4/4→6/8。原版は96 DPIの1280×752 px。MacはmacOS 15.6.1で子窓を最大化し、Transport Optionsを表示した。1280×828 ptと900×828 ptをRetina 2倍の2560×1656 pxと1800×1656 pxで撮影した。両幅で第2小節の途中からPlayして即時停止し、横スクロールバーのアクセシビリティ値で左端を2300 ticksに設定してからPlay Cursorを解除した。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-04/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-04/release.sha256)

## 操作結果

両幅でPlay From Startを押すと表示範囲と編集位置が0 ticksに戻り、Stop ImmediatelyとStop at Boundaryが出た。追従を解除したまま第2小節後半のルーラーをクリックすると、Elapsedはそのときの再生経過、Offsetは選んだ5386 ticksの時刻に更新された。以後は停止まで時刻表示と位置線を保持した。横表示範囲は0 ticksのまま。画像下部の位置線を測ると、両幅で先頭のx=532〜533 pxからx=1058〜1059 pxへ移り、後続画像でも同じ座標だった。比較画像は左から原版・1280 pt・900 ptで、上段が先頭再生後、下段がルーラー操作後。[画面比較](../../local/evidence/ui-fidelity/UIF-04-04/play-cursor-off-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-04/accessibility.json)

| 操作 | 1280 pt | 900 pt |
| --- | --- | --- |
| 解除後の停止画面 | Elapsed 0.736秒、Offset 3.455秒 | Elapsed 0.715秒、Offset 3.434秒 |
| 先頭再生後の固定表示 | Elapsed 0.736秒、Offset 0.000秒 | Elapsed 0.715秒、Offset 0.000秒 |
| ルーラー操作後の固定表示 | Elapsed 4.885秒、Offset 3.554秒 | Elapsed 5.760秒、Offset 3.554秒 |
| 即時停止後 | Elapsed 9.376秒、Offset 3.554秒。停止14328 ticks、編集5386 ticks | Elapsed 10.549秒、Offset 3.554秒。停止16131 ticks、編集5386 ticks |

48 kHzのCore Audio callbackでは、先頭再生のElapsedとOffsetの差が1フレーム未満で、最初の採取は131 ticks／0.085秒と311 ticks／0.203秒だった。先頭の固定表示とルーラー操作後の固定表示を各幅でそれぞれ3.8秒以上確認した。ルーラー操作をまたいで同じ再生回のtickと経過時間が連続し、経過時間の増分はcallbackのフレーム増分と1バッファ以内で一致した。先頭再生で増えた非無音フレームは両幅とも43,374。音響録音・聴取は未実施。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-04/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-04/narrow-series.jsonl) · [照合結果](../../local/evidence/ui-fidelity/UIF-04-04/verification.json) · [検査コード](../../local/evidence/ui-fidelity/UIF-04-04/verify.py)

## 受入

先頭再生時の表示の保持、再生中のルーラー操作とその後の保持を現行実装で受入。停止とクリックの時刻は原版の撮影と異なる。第2小節後半のOffsetは原版3.547秒、Mac 3.554秒で、採取したクリック位置に7 msの差がある。原版の追従ボタンはアイコン、Macはチェック付きのラベルで、位置線の配色にも差が残る。再生中に追従をオンに戻す操作はUIF-04-05で照合する。

製品コードの変更はない。両プロセスで無変更保存して通常終了し、Projectと両SGPは操作前と全バイト一致した。Play Cursor解除と編集位置5386 ticksは検証用View設定に保存された。Release CTest 144件が成功し、S2のStageの範囲WAV（0〜6144 ticks）と文書SMFはUIF-04-03と全バイト一致した。[保存物の照合](../../local/evidence/ui-fidelity/UIF-04-04/resave-check.log) · [CTest](../../local/evidence/ui-fidelity/UIF-04-04/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-04/s2.sha256)
