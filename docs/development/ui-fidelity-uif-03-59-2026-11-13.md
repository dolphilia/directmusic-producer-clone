# UIF-03-59 4/4のStart atの入力上下限

## 原版と比較条件

4/4・4小節の図13〜16では、Start atの下限が `1:1:1:0`、上限が `4:4:4:191`。入力中のBarは範囲外の値を表示でき、Bar 99をTabで確定すると4になり、Beatの値が選択される。Beat 9、Grid 9、Tick 999の確定後は4、4、191。本文では先頭の各下向きスピンと末尾の各上向きスピンで折り返さず、音楽長12288 ticksに対してStart 12287 ticksを保存した。[原版のStart Time](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#start-time) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-59/original.sha256)

UIF-03-58の小節指定の合成素材から、`segh` の音楽長を6144から12288 ticksに変更した。4/4・1拍4分割、TimeSigのみ、Track Group 1、120 BPM、Start 0、Repeat 0。ReleaseをRetina 2倍、1280×828 ptと900×828 ptで起動し、TreeのSegment1を選んでF11で浮動Propertiesを開いた。[入力SGP](../../local/evidence/ui-fidelity/UIF-03-59/baseline/Segment1.sgp) · [狭幅の本体](../../local/evidence/ui-fidelity/UIF-03-59/narrow-window.jpg)

## 入力と保存の照合

両幅でBar・Beat・Grid・Tickの各下向きスピンを押し、`1:1:1:0` のままを確認した。Bar 99は確定前にそのまま表示され、Tabで `4:1:1:0` になってBeatの `1` が選択された。続けてBeat 9、Grid 9、Tick 999を各欄で入力してTabを押すと `4:4:4:191`。各上向きスピンを押しても値を保持した。狭幅ではTick 999を入力し直し、Escで確定済みの191に戻した。[図13〜16との比較](../../local/evidence/ui-fidelity/UIF-03-59/start-comparison.png) · [上向きスピン後](../../local/evidence/ui-fidelity/UIF-03-59/main-max-spins.jpg) · [狭幅のEsc後](../../local/evidence/ui-fidelity/UIF-03-59/narrow-escape.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-59/accessibility.json)

保存したSGPは通常幅と狭幅で全バイト一致し、試験前との差分は `segh` のStart 0→12287 ticksだけだった。別プロセスで `4 Bars` と `4:4:4:191` を確認し、無変更で再保存したPROとSGPは全バイト一致した。別起動のPlay From Startは48 kHzのCore Audio callbackで残り31フレームを経過し、12288 ticksで自然終了した。TimeSigのみの素材のため、非無音フレームは0だった。[別起動のStart at](../../local/evidence/ui-fidelity/UIF-03-59/reopen-max.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-59/verification.json) · [Core Audio callback](../../local/evidence/ui-fidelity/UIF-03-59/reopen-monitor.json)

図13〜16の上下限、入力、保存を既存実装で受入。図16ではTickの次にTrack Group欄が選択され、MacではTrack Group 1を表示してInitial Tempo欄にフォーカスが移る。Macの浮動Propertiesは391×248 ptで、原版の391×200 pxとはタイトルバー、下段の高さ、選択色に差がある。Release CTest 144件が成功し、候補ZIPの整合性と収録実行ファイルの一致を確認した。Windowsでの再試験と音響録音・聴取は未実施。2小節に短縮したときの表示と保存値は次のケースで扱う。[CTest](../../local/evidence/ui-fidelity/UIF-03-59/ctest-release.log) · [候補ZIPと実行ファイルのSHA-256](../../local/evidence/ui-fidelity/UIF-03-59/release.sha256)
