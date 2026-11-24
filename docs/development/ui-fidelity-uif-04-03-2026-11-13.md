# UIF-04-03 停止中の横スクロールと位置の保持

## 原版と比較条件

SEG-11の `play-15-left-range` では、即時停止後に横スクロールバーで先頭側へ戻すと、位置線は画面外に出た。Offsetは25.950秒を保持し、画面で最初に見える小節番号は2。MacではUIF-04-02の2文書Projectを複製し、同じReleaseを使用した。Segment1は20小節・48384 ticks・Start 0・Repeat 0、4/4→6/8。子窓最大化、Play Cursorオン、本体1280×828 ptと900×828 pt、Retina 2倍で照合した。[原版の横スクロールとOffset](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md#現在位置からの-play-と停止) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-04-03/original.sha256) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-04-03/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-04-03/release.sha256)

## 操作結果

両幅で終盤を表示し、ルーラーで再生位置を選んでPlayし、左のStop Immediatelyで止めた。横スクロールつまみだけを左端へドラッグすると第1小節を表示し、停止位置線は画面外へ出た。元の範囲に戻すと位置線を同じ座標に再表示した。通常幅はつまみを右端へ戻し、狭幅はドラッグ後にスクロールバーのアクセシビリティ値で元の左端を再現した。[画面比較](../../local/evidence/ui-fidelity/UIF-04-03/scroll-stop-comparison.png) · [狭幅の先頭表示](../../local/evidence/ui-fidelity/UIF-04-03/narrow-left.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-03/accessibility.json)

| 操作 | 1280 pt | 900 pt |
| --- | --- | --- |
| 即時停止 | 39029 ticks、Offset 25.457秒 | 40022 ticks、Offset 26.103秒 |
| 左端と元の範囲を往復 | 左端27986→0→27986 ticks。停止位置とOffsetを保持 | 左端35000→0→35000 ticks。停止位置とOffsetを保持 |
| 元の範囲でルーラーをクリック | 編集位置36874 ticks、Offset 24.054秒 | 編集位置38871 ticks、Offset 25.354秒 |

ルーラーのクリック後も実際に停止したtickとElapsed 0.736秒を保持した。48 kHzのCore Audio callbackの状態、アクセシビリティの値、画面下部の赤い位置線のピクセルを照合した。停止時刻と戻した表示範囲は原版の撮影と異なる。Macでは横バーを左端まで動かして第1小節を表示した。[独立照合](../../local/evidence/ui-fidelity/UIF-04-03/verification.json) · [検査コード](../../local/evidence/ui-fidelity/UIF-04-03/verify.py)

## 受入

横スクロール中の停止位置・Offset保持、位置線の消失と復帰、ルーラーでの編集位置変更を現行実装で受入。比較区間は4音の後で、callbackの非無音フレームは0。音響録音・聴取は未実施。無変更再保存の前後でProjectと両SGPは全バイト一致し、Release CTest 144件が成功した。S2の範囲WAVと文書SMFはUIF-04-02と全バイト一致した。[保存物の照合](../../local/evidence/ui-fidelity/UIF-04-03/resave-check.log) · [CTest](../../local/evidence/ui-fidelity/UIF-04-03/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-04-03/s2.sha256)
