# UIF-03-67 全長外の音楽StartとClock Time Loopの再読込

## 原版と比較条件

原版の最初の再読込ではProject Treeが表示され、Segment子窓を開く途中に白い領域が現れた後、`SegmentDesigner.ocx` の例外 `0xc0000005` で異常終了した（図40）。別Projectの対照Gでは同じ `segh` でSegmentとLoopタブが開き、Repeat 1とClock Time 1000／5000 msを表示した（図38）。同じヘッダーで開いた記録があるため、音楽Startが全長外にあることだけで異常終了の原因は確定できない。原版の保存ファイルとエラーログはcheckoutにないため、本文・図の観測値を使った。[原版の再読込記録と図38・40](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#再読込の比較と異常終了) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-67/original.sha256)

Macの比較にはUIF-03-63の2つの保存済みProjectを複製した。音楽長6144 ticks、4/4・1拍4分割・TimeSigのみ・120 BPM、Repeat 1、Clock Time 1000／5000 ms。両SGPの差は `segh` の音楽Startフィールドだけで、全長外の12287 ticksと範囲内の6143 ticksを比較した。浮動Propertiesは391×200 pt、本体は1280×828 ptと900×828 pt。UIF-03-66の実行ファイルをハッシュで確認して使用した。[入力のSHA-256](../../local/evidence/ui-fidelity/UIF-03-67/input.sha256) · [ReleaseのSHA-256](../../local/evidence/ui-fidelity/UIF-03-67/release.sha256)

## 再読込、再保存、終了

全長外の対照は両幅でProject Tree、2小節と4/4のTimeSigが読めるSegment子窓、Repeat 1と1000／5000 msのLoopタブまで開いた。範囲内の対照も900 ptで開き、両対照ともSegmentタブの表示は2 Bars・Start at `2:4:4:191` だった。図38の原版ではTimeSig行はあるが目盛りと拍子値は空だった。Macの通常サイズの子窓とmacOSのウィンドウ枠にも差がある。[原版との比較](../../local/evidence/ui-fidelity/UIF-03-67/reopen-comparison.png) · [全長外のStart](../../local/evidence/ui-fidelity/UIF-03-67/over-start.jpg) · [範囲内のStart](../../local/evidence/ui-fidelity/UIF-03-67/control-start.jpg)

全長外の対照を別プロセスで開き、Segment子窓だけを閉じてからTreeのSegment行をダブルクリックした。TimeSigのみの既存Segmentで開くAdd New TracksをCancelすると、TimelineとLoopタブを再表示できた。図38・40にはこのダイアログが写っておらず、この対照で原版が出すかは未確認。保存後は両対照でFileメニューのClose ProjectによりTreeが空になり、Quitで終了コード0を確認した。無変更再保存の前後で各PROとSGPは全バイト一致し、12287／6143 ticksをそれぞれ保持した。[Treeからの操作記録](../../local/evidence/ui-fidelity/UIF-03-67/accessibility.json) · [Add New Tracks](../../local/evidence/ui-fidelity/UIF-03-67/over-tree-reopened.jpg) · [再保存の照合](../../local/evidence/ui-fidelity/UIF-03-67/resave-check.log)

## 再演奏と受入

両対照は48 kHzのCore Audio callbackで1回折り返し、Elapsed 9秒、終端Offset 5秒、7680 ticksで自然終了した。Clock Timeの参照開始位置は両方とも0で、TimeSigのみのため非無音フレームは0。Release CTest 144件成功、S2の範囲WAVと文書SMFはUIF-03-66と全バイト一致した。音響録音・聴取は未実施。[RIFFとcallbackの検査](../../local/evidence/ui-fidelity/UIF-03-67/verification.json) · [全長外のcallback](../../local/evidence/ui-fidelity/UIF-03-67/over-closed-monitor.json) · [範囲内のcallback](../../local/evidence/ui-fidelity/UIF-03-67/control-closed-monitor.json) · [CTest](../../local/evidence/ui-fidelity/UIF-03-67/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-03-67/s2.sha256)

図38の再読込と今回のMac対照の保存・通常終了を現行実装で受入。図40の異常終了の原因は原版の再調査事項として残す。次は図42の対照Hで、同じ3.250秒のLengthと表示用倍精度値の違いを照合する。
