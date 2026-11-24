# UIF-03-64 Clock Time Startの負数入力と訂正

## 原版と比較条件

原版の図29では、Start 1000 ms・End 5000 msのLoopでStartに `-1` を入力してTabを押すと、Segment Designerの警告が開く。図30ではOKを押した後にStartへ戻り、`-1` が選択される。本文に0への訂正を記録している。MacではUIF-03-63の再読込用素材を複製し、4/4・1拍4分割・2小節・TimeSigのみ・120 BPM・Repeat 1で比較した。Releaseの本体は1280×828 ptと900×828 pt。Retinaの採取画像は2倍で、比較図は論理寸法に縮小した。[原版の手順と図29・30](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#clock-time-looping) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-64/original.sha256)

## 修正とGUI照合

修正前は入力制限でマイナス記号が落ち、TabでStart 1 msが確定して保存された。Clock Timeの数値欄にマイナス記号を入力できるようにし、先頭にマイナスのある入力の確定時に警告を表示した。警告を閉じると同じ欄にフォーカスが戻り、入力全体が選択される。警告は白い本文、黄色の三角アイコン、右下に点線の付く75×23 ptのOKを使う。原版の外形は約221×148 px、Macは221×150 ptで、macOSのタイトルバーと英語の `Enter a nonnegative number.` を採用した。Propertiesは原版の391×200 pxに対してMacで391×248 pt。下部余白、入力欄の選択色、ウィンドウ枠に差が残る。[修正前のTab確定](../../local/evidence/ui-fidelity/UIF-03-64/before-tab.jpg) · [比較図](../../local/evidence/ui-fidelity/UIF-03-64/negative-clock-time-comparison.png) · [実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

両幅で `-1` を入力してTabで警告を表示し、通常幅ではOKのクリック、狭幅ではReturnで閉じた。操作記録で警告中のOKのフォーカスと、閉じた後にStartの `-1` 全体が選択されていることを確認した。通常幅のEscで1000 msに戻り、Save Project後のPROとSGPは入力前と全バイト一致した。選択された `-1` を `0` で上書きし、通常幅はTab、狭幅はReturnで確定した。どちらもEndは5000 ms。別プロセスでも0／5000 msを再表示した。[フォーカスと操作の記録](../../local/evidence/ui-fidelity/UIF-03-64/accessibility-final.json) · [Esc後の保存](../../local/evidence/ui-fidelity/UIF-03-64/styled-main-cancel.sha256) · [別起動](../../local/evidence/ui-fidelity/UIF-03-64/styled-reopen-corrected.jpg)

## 保存、再生、受入

両幅の保存SGPは同一で、入力前との差は `segh` のClock Time Start領域だけだった。100 ns単位で10000000から0へ変わり、End 50000000、音楽長6144 ticks、音楽のStart 6143 ticks、Repeat 1を保持した。別起動後の無変更保存でPROとSGPのSHA-256は一致した。[独立したRIFF照合](../../local/evidence/ui-fidelity/UIF-03-64/verification.json) · [別起動前後のSHA-256](../../local/evidence/ui-fidelity/UIF-03-64/styled-main-corrected.sha256)

48 kHzのCore Audio callbackで1回折り返し、Elapsed 10秒・終端Offset 5秒・7680 ticksで自然終了した。停止後のStatus Barは編集位置に戻り、Offset 0秒を表示した。TimeSigのみの素材で非無音フレームは0。S2の範囲WAVと文書SMFはUIF-03-63と全バイト一致した。[Core Audio callback](../../local/evidence/ui-fidelity/UIF-03-64/styled-reopen-callback.json) · [停止後の画面](../../local/evidence/ui-fidelity/UIF-03-64/styled-reopen-ended.jpg) · [S2書き出しのSHA-256](../../local/evidence/ui-fidelity/UIF-03-64/s2.sha256)

図29・30の警告、選択、訂正と取消しを修正して受入。Release CTest 144件とcore ASan／UBSan 143件が成功し、候補ZIPと実行ファイルの一致を確認した。今回の原版比較は既存のWindows観測による。音響録音・聴取は未実施。次は図31・32でClock Time選択中のResetを照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-03-64/ctest-release.log) · [ASan／UBSan](../../local/evidence/ui-fidelity/UIF-03-64/ctest-core-asan.log) · [Release候補のSHA-256](../../local/evidence/ui-fidelity/UIF-03-64/release.sha256)
