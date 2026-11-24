# UIF-03-66 Clock Time Endの32ビット境界

## 原版と比較条件

原版の図33・34ではEnd 429496／429497 msをTabで確定できる。図35では、429497 msを保存してSegmentタブからLoopタブに戻るとEndが0と表示される。本文で確認された4件の保存値は、入力を100 ns単位に換算した値の下位32ビットと一致する。原版での別プロセス復元と再生は、この4入力について未観測。MacではUIF-03-65の素材を複製し、4/4・1拍4分割・2小節・120 BPM・TimeSigのみ・Repeat 1、Clock Time Start 0 msで比較した。本体は1280×828 ptと900×828 pt。浮動Propertiesは原版画像の391×200 pxに合わせて391×200 ptとし、Retina画像を比較図では50%に縮小した。[原版の手順と図33〜35](../../legacy/windows/docs/analysis/original-gui/seg-10-properties-bounds.md#clock-time-looping) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-66/original.sha256)

## 画面と保存

修正前のMacでも4入力を確定できた。10桁のEndは狭い入力欄で先頭が隠れた。Clock Time欄の文字を10.5 ptにし、Endのラベルと余白を詰めて入力欄を広げた。900 ptの本体と391×200 ptのPropertiesで、2147483647／2147483648の全桁を確認した。1280 ptで429496／429497を照合し、TabとReturnによる確定、保存、Segment→Loopのタブ切替と別プロセスの再表示を確認した。macOSのタイトルバーと入力欄の寸法に差が残る。[修正前の10桁](../../local/evidence/ui-fidelity/UIF-03-66/narrow-2147483647-entered.jpg) · [原版との比較](../../local/evidence/ui-fidelity/UIF-03-66/clock-end-comparison.png) · [修正後の10桁](../../local/evidence/ui-fidelity/UIF-03-66/final-narrow-2147483648-reopen.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-03-66/accessibility.json)

| End入力（ms） | 原版の保存値（100 ns） | Macの保存値（100 ns） |
| ---: | ---: | ---: |
| 429496 | 4294960000 | 4294960000 |
| 429497 | 2704 | 4294970000 |
| 2147483647 | 4294957296 | 21474836470000 |
| 2147483648 | 0 | 21474836480000 |

入力した時刻と保存・再生に使う時刻を揃えるため、既存の64ビット保存を維持する。429497 msはタブ切替と別起動後も429497と表示した。入力値の比較に加え、原版の記録値2704と0をMacの検証用コピーの `segh` に設定した。各対照は0.2704 msと0 msで開き、無変更再保存したPROとSGPは全バイト一致した。2704を原版が0と表示する差は、Macで100 ns単位の値を表示するため残る。[RIFFの照合](../../local/evidence/ui-fidelity/UIF-03-66/verification.json) · [検証用コピーの無変更再保存](../../local/evidence/ui-fidelity/UIF-03-66/legacy-reopen.sha256) · [64ビットの読込](../../modules/formats/src/directmusic.cpp)

## 再演奏と受入

48 kHzのCore Audio callbackで、429497 msは4秒を越えて再生し、途中で停止できた。長い設定の自然終了までは測っていない。記録値2704の対照は1回の折り返しを含め26フレームで自然終了し、End 0の対照は2小節全体を1回繰り返して8秒で自然終了した。TimeSigのみのため非無音フレームは0。Release CTest 144件成功、S2の範囲WAVと文書SMFはUIF-03-65と全バイト一致し、候補ZIPとビルドの実行ファイルも一致した。音響録音・聴取は未実施。[429497 msの停止](../../local/evidence/ui-fidelity/UIF-03-66/final-main-callback.json) · [記録値2704のcallback](../../local/evidence/ui-fidelity/UIF-03-66/legacy-429497-callback.json) · [記録値0のcallback](../../local/evidence/ui-fidelity/UIF-03-66/legacy-2147483648-callback.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-03-66/ctest-release.log) · [S2のSHA-256](../../local/evidence/ui-fidelity/UIF-03-66/s2.sha256) · [候補のSHA-256](../../local/evidence/ui-fidelity/UIF-03-66/release.sha256)

入力と表示を修正して受入。原版の32ビット折り返しは再現せず、既存ファイルの記録値は保持する。次は図38・40で、原版で初回の再読込結果が異なった同じ `segh` の条件を照合する。
