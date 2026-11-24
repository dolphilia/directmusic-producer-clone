# UIF-03-62 Music Time Loopingの端点の交差とReset

## 原版と比較条件

原版の図24〜26では2小節・Repeat 1で、EndのBarを1にしてTabを押すと両端が0／1 tickになる。続けてStartのBarをスピンで2にすると3072／3073 ticks、Resetでは0／6144 ticks。全長のEnd `3:1:1:0` でBarの上向きスピンを押しても値を保持する。Mac側はUIF-03-61の保存済みRepeat 1を複製した。4/4・1拍4分割、120 BPM、TimeSigのみ。Retina 2倍のReleaseを1280×828 ptと900×828 ptで照合した。[原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#repeat-と-music-time-looping) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-62/original.sha256)

## 修正と操作の照合

修正前はEndをStartより前へ移すと確定後に元の端点が表示された。Music Timeの入力を拍子とSegment長に沿って補正し、端点が交差した場合は編集した位置を基準に幅1 tickへ調整した。Startの上限は最終tick、Endの上限は終端。各欄のスピンは既存の小さい矩形の描画に揃えた。[修正前](../../local/evidence/ui-fidelity/UIF-03-62/before-end-cross.jpg) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

両幅でStartを `2:1:1:0` にしてからEndのBarへ1を入力し、Tabで確定した。Start `1:1:1:0`・End `1:1:1:1` になり、EndのBeat欄へフォーカスが移った。通常幅はStartのBarの上向きスピン、狭幅はUpキーで両端を `2:1:1:0`／`2:1:1:1` にした。狭幅では確定前にEscで元の端点へ戻ることも確認した。Reset後は `1:1:1:0`／`3:1:1:0`、上向きスピンでもEndを保持。Undoで1 tick幅、Redoで全長に戻った。[図24〜26との比較](../../local/evidence/ui-fidelity/UIF-03-62/loop-comparison.png) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-62/accessibility.json)

## 保存、再生、受入

RIFFの独立検査で端点0／1、3072／3073、0／6144 ticksを確認した。Repeat 1と端点以外のデータは同じだった。両幅のReset後のSGPは全バイト一致した。3072／3073とReset後の2条件を別プロセスで読み戻し、無変更再保存したPROとSGPのハッシュも一致した。[別起動の1 tick幅](../../local/evidence/ui-fidelity/UIF-03-62/reopen-short.jpg) · [別起動の全長](../../local/evidence/ui-fidelity/UIF-03-62/reopen-reset.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-62/verification.json)

48 kHzのCore Audio callbackで1 tick幅は4秒に31フレームを加えて自然終了し、Reset後は全長を2回再生して8秒で自然終了した。素材に音符がなく非無音フレームは0。S2のStageの範囲WAVと文書SMFはUIF-03-61の基準と一致した。[短いループのcallback](../../local/evidence/ui-fidelity/UIF-03-62/short-callback.json) · [全長ループのcallback](../../local/evidence/ui-fidelity/UIF-03-62/reset-callback.json) · [S2の書き出し結果](../../local/evidence/ui-fidelity/UIF-03-62/s2.sha256)

図24〜26の端点編集とResetを修正して受入。浮動Propertiesのタイトルバー、余白、Resetボタンのフォーカス枠には差が残る。Release CTest 144件、候補ZIPの整合性と実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。[Release CTest](../../local/evidence/ui-fidelity/UIF-03-62/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-62/release.sha256)
