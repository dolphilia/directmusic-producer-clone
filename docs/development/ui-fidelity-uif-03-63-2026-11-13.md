# UIF-03-63 Clock Time Loopingの逆順と全長を超えるEnd

## 原版と比較条件

原版の図27では2小節・Repeat 1で、Clock Time LoopingのStart 1000 msに対してEnd 500 msを入力しても両方を保持する。図28では全長4秒を超えるEnd 5000 msを保持し、図37の別Projectでも読み戻せた。本文の `segh` 解析ではStart 10000000、End 5000000または50000000（100 ns単位）。音楽のStartを6143 ticksへ直した再読込用の逆順対照は、図39の子窓が白い状態の後に原版が異常終了した。Mac側はUIF-03-62の全長Reset後の素材を複製し、音楽のStartを12287 ticksとした。4/4・1拍4分割、長さ6144 ticks、TimeSigのみ、120 BPM、Repeat 1。再読込用の2対照は原版の手順に合わせて音楽のStartだけ6143 ticksにした。[原版の端点入力](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#clock-time-looping) · [原版の再読込](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#再読込の比較と異常終了) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-63/original.sha256)

## 修正とGUI照合

修正前は1000／500 msの確定で順序のエラーが出て、Endは0に戻った。1000／5000 msは修正前から確定できた。逆順のClock Time端点を保持できるよう変更した。再生時はStartが明示End以上のループを省略し、Status BarのPlayback noticesに理由を出す。再生長には明示のClocktime Lengthがあればその長さ、なければ音楽長を使う。順序が正しい1000／5000 msでは、従来どおり明示Endを再生終端として使う。[修正前](../../local/evidence/ui-fidelity/UIF-03-63/before-reversed.jpg) · [端点の保存処理](../../modules/formats/src/segment_edit.cpp) · [再生の準備](../../apps/desktop/src/playback/SegmentPlayback.cpp)

Releaseの1280×828 ptと900×828 ptで、Clock Timeに切り替えると0／0が表示され、Music Timeの欄とスピンが無効になった。両幅で1000／500 msと1000／5000 msを確定して保存した。狭幅はEnd入力中のEscで0へ戻ることと、5000をReturnで確定できることも確認した。別プロセスではどちらもTimelineとLoopタブが開き、入力値を再表示した。Mac版はTimelineの目盛りとTimeSig値が読める。原版の図37では空だった。[図27・28・37との比較](../../local/evidence/ui-fidelity/UIF-03-63/clock-loop-comparison.png) · [逆順の別起動](../../local/evidence/ui-fidelity/UIF-03-63/reopen-reversed-timeline.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-63/accessibility.json)

## 保存、再生、受入

独立したRIFF照合で、両幅の保存値は原版の記録と一致した。TimeSig、音楽長6144 ticks、音楽のLoop端点0／6144、Repeat 1を保持した。別起動した両対照の無変更再保存後もPROとSGPのSHA-256は一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-63/verification.json)

48 kHzのCore Audio callbackで、逆順の対照はループを省略して4秒で自然終了した。1000／5000 msの対照は1回折り返してElapsed 9秒・終端Offset 5秒で自然終了した。TimeSigのみの素材で非無音フレームは0。S2の範囲WAVと文書SMFはUIF-03-62の基準に一致した。[逆順のcallback](../../local/evidence/ui-fidelity/UIF-03-63/reversed-callback.json) · [5000 msのcallback](../../local/evidence/ui-fidelity/UIF-03-63/over-callback.json) · [S2の書き出し結果](../../local/evidence/ui-fidelity/UIF-03-63/s2.sha256)

図27・28・37の入力、保存、再読込を修正して受入。逆順での再生は原版の実測がなく、Mac側でループを省略する扱いを採用した。Release CTest 144件、core ASan／UBSan 143件、候補ZIPと実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。[Release CTest](../../local/evidence/ui-fidelity/UIF-03-63/ctest-release.log) · [ASan／UBSan](../../local/evidence/ui-fidelity/UIF-03-63/ctest-core-asan.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-63/release.sha256)
