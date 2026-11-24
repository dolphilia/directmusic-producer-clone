# UIF-04-05 再生中のPlay Cursor再有効化

## 原版と比較条件

SEG-11の `play-19-off-fixed` では、追従解除中の編集位置線は第2小節後半にあり、Elapsed 9.760秒とOffset 3.547秒を表示した。Play Cursorをオンに戻した `play-cursor-restored-01` では、第13小節の番号から第20小節までが見え、位置線は第20小節内、Elapsed 30.498秒、Offset 30.497秒。停止ボタンが出たままで、本文には後続フレームでも位置線が進んだとある。公開本文と両画像を確認した。本文が参照する連続撮影ログはこのチェックアウトにない。[原版の追従復帰](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md#play-cursor-を解除したまま編集位置を動かす) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-05/original.sha256)

UIF-04-04の2文書Projectを複製し、同じReleaseを使用した。Segment1は20小節・48384 ticks・Start 0・Repeat 0、4/4→6/8。原版は96 DPI・1280×752 px。MacはmacOS 15.6.1でTransport Optionsを表示して子窓を最大化し、本体1280×828 ptと900×828 ptをRetina 2倍で撮影した。追従を解除して先頭再生し、第2小節後半のルーラーをクリックして編集位置を5386 ticksに置いた。後続フレームを確保するため、両幅で実際の再生位置が第19小節に入ってから追従をオンに戻した。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-05/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-05/release.sha256)

## 操作結果

オンへ戻す直前の画面は両幅で第1小節側を表示し、Elapsed 1.568秒とOffset 3.554秒を保持した。48 kHzのCore Audio callbackでは、追従オフの最後の採取で第19小節に進み、再生位置は初期の横表示範囲を越えていた。オンへ戻すと表示範囲が曲の終盤へ移り、停止ボタンを維持したまま位置線と両時刻が進んだ。再生回は切り替わらず、時刻の増分は操作の前後でcallbackのフレーム増分と1バッファ以内で一致した。比較画像は左から原版・1280 pt・900 ptで、上段が復帰前、下段が復帰後。[画面比較](../../local/evidence/ui-fidelity/UIF-04-05/play-cursor-restored-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-05/observations.json) · [検査結果](../../local/evidence/ui-fidelity/UIF-04-05/verification.json)

| 項目 | 1280 pt | 900 pt |
| --- | --- | --- |
| callbackの位置。追従オフの最終採取 → オンの最初の採取 | 43951 → 44262 ticks | 43984 → 44278 ticks |
| 横表示範囲の左端。追従オフ → オン | 0 → 27986 ticks。最初に見える小節番号は13 | 0 → 35768 ticks。最初に見える小節番号は16 |
| 追従復帰後のElapsedとOffset | ともに29.461 → 29.643秒 | ともに29.451 → 29.653秒 |
| 画面下部の位置線のx座標 | 1058〜1059 → 2224〜2225 → 2244〜2245 px | 1058〜1059 → 1464〜1465 → 1488〜1489 px |

両幅で48384 ticks・31.5475625秒まで再生して自然終了し、第1小節・編集位置0 ticks・Offset 0.000秒・緑の再生ボタンへ戻った。先頭からの非無音フレームは両幅43,374。追従復帰は最後の音より後に行った。音響録音・聴取は未実施。[通常幅のcallback](../../local/evidence/ui-fidelity/UIF-04-05/main-series.jsonl) · [狭幅のcallback](../../local/evidence/ui-fidelity/UIF-04-05/narrow-series.jsonl) · [検査コード](../../local/evidence/ui-fidelity/UIF-04-05/verify.py)

## 受入と残差

再生中の追従復帰、横表示範囲と位置線の移動、時刻の連続更新を現行実装で受入。比較時刻の差により原版の位置線は第20小節、Macの最初の画像は第19小節。追従ボタンの外観と位置線の配色にも差がある。追従後の左端付近では、原版の薄い `120.00`・`6/8`・`Band0` に対し、Macは `96.50`・`4/4` を表示し、`Band0` は見えない。MacのTransportとcallbackは120 BPMで、ルーラーの6/8の目盛りと再生時刻は進んでいる。停止中の手動スクロールを扱ったUIF-03-29の記録を引き継ぎ、追従時のラベルはUIF-04-06で照合する。[Macのラベル拡大](../../local/evidence/ui-fidelity/UIF-04-05/ruler-detail.png) · [停止中の手動スクロール](ui-fidelity-uif-03-29-2026-11-13.md)

製品コードの変更はない。両プロセスで無変更保存して通常終了し、Projectと両SGPは操作前と全バイト一致した。Release CTest 144件が成功し、S2のStageの範囲WAV（0〜6144 ticks）と文書SMFはUIF-04-04と全バイト一致した。[保存物の照合](../../local/evidence/ui-fidelity/UIF-04-05/resave-check.log) · [CTest](../../local/evidence/ui-fidelity/UIF-04-05/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-05/s2.sha256)
