# UIF-03-43 Segment Lengthでピックアップだけを一括解除

## 原版と比較条件

図44では第1 Partが追加2・ピックアップ0、第2 Partが追加0・ピックアップ1のとき、Segment LengthはClocktime 8秒・4小節、追加2・ピックアップオンを表示する。図45ではピックアップだけを解除し、第1小節が鍵盤の右端に揃う。第1 Partの本体の右に灰色の格子が2小節、第2 Partは本体4小節、3音は第1 Partの本体にある。参照先の原版SGP `229-global-pickup-only-Segment1.sgp` は手元のcheckoutにない。[観測本文](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#2つの-sequence-part-での表示と反映) · [図44](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-44-mixed-zero-second.jpg) · [図45](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-45-pickup-off.jpg)

UIF-03-42の保存を複製した。macOS 15.6.1のRelease、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／小節、停止中。第1 Partは展開、第2 Partは折り畳み。第2 PartのPropertiesのChangeから追加を2→0に下げ、ピックアップ1を保った。比較用の編集カーソルは第1小節の先頭に置いた。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-43/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-43/original.sha256)

## GUIと保存の照合

TreeのSegment1を選んでF11からLengthを開き、追加2・ピックアップオン、Clocktime 8秒・4小節を確認した。Display pick-up barだけをオフにし、通常幅ではEscで取り消した。再表示は2・オン、保存したSGPとPROは解除前と全バイト一致。その後同じ解除をOKで確定し、狭幅ではReturnで確定した。両幅で警告を挟まずSegment Propertiesに戻り、Lengthは `0:08:000` のままだった。[解除前のLength](../../local/evidence/ui-fidelity/UIF-03-43/main-length-before.jpg) · [入力したオフ](../../local/evidence/ui-fidelity/UIF-03-43/main-draft-off.jpg) · [確定後のProperties](../../local/evidence/ui-fidelity/UIF-03-43/main-confirmed.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-43/accessibility.json)

ピックアップ格子が消えると、第1小節は96 pt左へ移って鍵盤の右端に揃った。第1 Partの本体の右に2小節の格子が残り、第2 Partは本体の末尾で終わった。3音の小節と鍵盤上の位置は一致し、Propertiesは第1 Partが2・0、第2 Partが0・0。Lengthの再表示は2・オフだった。[解除前](../../local/evidence/ui-fidelity/UIF-03-43/main-grid-before.jpg) · [原版とMacの比較（上が原版）](../../local/evidence/ui-fidelity/UIF-03-43/grid-comparison.png) · [狭幅の確定後](../../local/evidence/ui-fidelity/UIF-03-43/narrow-grid-after.jpg)

Undoでピックアップ格子が戻り、SGPは解除前と全バイト一致した。Redo、狭幅、別プロセスで無変更のOK後に再保存したSGPも、最初の解除後のSGPと一致した。MacのSGPでは第2 Partのピックアップを保持していた `qExB` が削除され、残りの末端チャンクはすべて一致。第1 Partの追加2、第2 PartのPChannel宣言、音楽長12288 ticks、参照時間長80000000（100 ns単位）、3音の実開始0・2112・9984 ticksと長さ191 ticksを確認した。[Undo](../../local/evidence/ui-fidelity/UIF-03-43/main-undo-grid.jpg) · [Redo](../../local/evidence/ui-fidelity/UIF-03-43/main-redo-grid.jpg) · [別起動のLength](../../local/evidence/ui-fidelity/UIF-03-43/reopen-length.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-43/verification.json)

## 再演奏と受入

別プロセスでPlay From Startを実行し、48 kHzのCore Audio callbackで20061非ゼロフレーム、12288 ticks・8.000秒での自然終了と終了後のピーク0を確認した。SMFと本体範囲WAVはUIF-03-42の対照とそれぞれ全バイト一致。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。[自然終了](../../local/evidence/ui-fidelity/UIF-03-43/ended.jpg) · [Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-43/callback.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-43/mixed.mid) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-03-43/body.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-43/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-43/release-archive.sha256)

図44・45のピックアップだけの一括解除を既存実装で受入。原版との行高・ウィンドウ枠の差が残る。赤いカーソルとOffsetは比較時の編集位置が異なる。Windowsでの再試験と音響録音・聴取は未実施。図46〜49のProjectを閉じる操作、終了後のView、保存からの復旧は次のケースで扱う。
