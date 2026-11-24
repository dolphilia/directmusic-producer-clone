# UIF-03-61 Music Time LoopingのRepeatとInfinite

## 原版と比較条件

原版の図20〜23ではRepeatの範囲が0〜32767で、両端のスピンは折り返さない。Repeat 0ではMusic Timeの端点とResetが無効。2小節の全長ループは `1:1:1:0`〜`3:1:1:0`。Infiniteに切り替えた直後は有限値が灰色で残る。保存を挟んで解除すると0になり、Repeat 1から保存せずにオン・オフすると1に戻る。本文の保存値は有限上限 `0x00007fff`、Infinite `0xffffffff`。Mac側はUIF-03-58の小節指定の対照を複製した。4/4・1拍4分割、6144 ticks、Start 0、120 BPM、TimeSigのみ。1280×828 ptと900×828 ptのReleaseで検証した。[原版のRepeatとInfinite](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#repeat-と-music-time-looping) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-61/original.sha256)

## 修正と操作の照合

修正前は0で下向きスピンを押すとエラーが出て、99999が有限値として確定した。Infiniteを保存しても、同じプロセスでは解除時に99999へ戻った。Repeat欄の入力・スピンを0〜32767に収め、Repeatの矢印を小さい矩形の枠にした。有限値は文書ごとに保持し、保存が成立した時点で文書の保存番号が変わることを使ってリセットする。既存の32767を超える有限値は読み込んだまま保持し、下向きスピンや新しい入力で範囲内に収める。[修正前の下限](../../local/evidence/ui-fidelity/UIF-03-61/before-min.jpg) · [修正前の保存後解除](../../local/evidence/ui-fidelity/UIF-03-61/before-release-infinite.jpg) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

通常幅では下向きスピン後もRepeat 0でエラーが出ず、端点とResetは無効だった。両幅で99999をTabで確定すると32767になり、上向きスピンを押しても値を保持した。端点は `1:1:1:0`〜`3:1:1:0`。通常幅でInfiniteを選ぶとRepeat 32767が灰色のまま表示され、保存して同じプロセスで解除すると0になった。狭幅ではRepeat 1からInfiniteをオンにし、保存せずにSpaceで解除すると1に戻った。保存済みInfiniteを別起動した場合も解除で0、UndoでInfiniteに戻った。有限32767も別起動で復元した。[図20〜23との比較](../../local/evidence/ui-fidelity/UIF-03-61/repeat-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-61/accessibility.json)

## 保存、再生、受入

独立したRIFF照合で、Repeat 0、1、32767、`0xffffffff` を確認した。各SGPの差分は `segh` のRepeatだけで、Music Timeの保存端点0／0は全長を示す。Infinite解除をUndoした別起動のPROとSGPは元の保存値と全バイト一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-61/verification.json)

48 kHzのCore Audio callbackでRepeat 1は全長を2回再生し、Elapsed 8.000秒・終端Offset 4.000秒で自然終了した。別起動したInfiniteは4秒で折り返した後も再生し、Stopで終了した。TimeSigのみの素材で非無音フレームは0。S2の範囲WAVと文書SMFもUIF-03-60の基準に一致した。[Repeat 1のcallback](../../local/evidence/ui-fidelity/UIF-03-61/repeat-one-callback.json) · [Infiniteのcallback](../../local/evidence/ui-fidelity/UIF-03-61/infinite-playing-callback.json) · [S2の書き出し結果](../../local/evidence/ui-fidelity/UIF-03-61/s2.sha256)

図20〜23の入力、表示、保存前後の解除を修正して受入。タイトルバー、Music Time端点の矢印、無効欄の色に外観差がある。Release CTest 144件、候補ZIPの整合性と実行ファイルの一致を確認した。有限32767の全周回、Windowsでの再試験、音響録音・聴取は未実施。[Release CTest](../../local/evidence/ui-fidelity/UIF-03-61/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-61/release.sha256)
