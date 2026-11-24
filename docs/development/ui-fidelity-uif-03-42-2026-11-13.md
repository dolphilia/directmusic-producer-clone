# UIF-03-42 Segment Lengthで追加小節数だけを一括変更

## 原版と比較条件

Windowsの観測本文では、第1 Partが追加4・ピックアップ0、第2 Partが追加3・ピックアップ1の状態から、Segment LengthのExtension barsに2を入力して確定した。図42のPChannel 1は追加2・ピックアップ0、図43のPChannel 2は追加2・ピックアップ1。本文は3音の時刻・長さ・音高が保存後も一致したと記録している。参照先の原版SGP `212-global-extension-only-Segment1.sgp` は手元のcheckoutにない。[観測本文](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#2つの-sequence-part-での表示と反映) · [図42](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-42-first-after-global.jpg) · [図43](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-43-second-after-global.jpg)

UIF-03-41のSGPとPROを複製した。macOS 15.6.1のRelease、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、96 pt／小節、停止中。第1 Partは展開、第2 Partは折り畳みとした。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-42/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-42/original.sha256)

## GUI・保存の照合

Segment1を選んでF11からLengthを開いた。Clocktime 8秒・4小節、三本のダッシュ、ピックアップオンを確認し、Extension barsだけを2に置き換えた。通常幅ではEscで取り消し、再表示でダッシュ・オンに戻ることを確認した。取消し後に保存したSGPとPROは入力と全バイト一致。続いて同じ値を入力し、通常幅はOKをクリック、狭幅はReturnで確定した。両幅とも警告を挟まず、Lengthが `0:08:000` のSegment Propertiesに戻った。[入力した2](../../local/evidence/ui-fidelity/UIF-03-42/main-length-draft.jpg) · [Esc後の再表示](../../local/evidence/ui-fidelity/UIF-03-42/main-after-escape.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-42/accessibility.json)

両幅でPart Propertiesを個別に開き、第1 Partは追加2・ピックアップ0、第2 Partは追加2・ピックアップ1を確認。Timelineでは第1 Partの右端が192 pt、第2 Partが96 pt縮まり、両方が本体の2小節先で揃った。第2 Partの左に1小節の格子が残り、第1 Partの3音は同じ位置。900 ptでは横スクロールで追加範囲を表示した。[Partの比較（上が原版）](../../local/evidence/ui-fidelity/UIF-03-42/parts-comparison.png) · [格子の変更前後](../../local/evidence/ui-fidelity/UIF-03-42/grid-comparison.png) · [狭幅の横スクロール](../../local/evidence/ui-fidelity/UIF-03-42/narrow-scroll.jpg)

1回のUndoで両Partの格子が元に戻り、保存したSGPは入力と全バイト一致した。1回のRedoで両Partが追加2になり、Redo、狭幅、別プロセスで開いて無変更OK後に再保存したSGPは、最初の確定後のSGPと全バイト一致した。独立したRIFF解析では、第1・第2 Partの `qExB` にある追加小節数4→2と3→2だけが変わった。音楽長12288 ticks、参照時間長80000000（100 ns単位）、B4・C5・B4の実開始0・2112・9984 ticksと長さ191 ticksを確認した。[Undo](../../local/evidence/ui-fidelity/UIF-03-42/main-undo-grid.jpg) · [Redo](../../local/evidence/ui-fidelity/UIF-03-42/main-redo-grid.jpg) · [別起動のLength](../../local/evidence/ui-fidelity/UIF-03-42/reopen-length.jpg) · [独立検査](../../local/evidence/ui-fidelity/UIF-03-42/verification.json)

## 再演奏と受入

別プロセスでPlay From Startを実行し、48 kHzのCore Audio callbackで20061非ゼロフレーム、12288 ticks・8.000秒での自然終了と終了後のピーク0を確認した。SMFと本体範囲WAVはUIF-03-41の対照とそれぞれ全バイト一致した。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。[自然終了](../../local/evidence/ui-fidelity/UIF-03-42/ended.jpg) · [Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-42/callback.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-42/mixed.mid) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-03-42/body.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-42/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-42/release-archive.sha256)

図42・43の一括変更と各Partのピックアップ保持を既存実装で受入。Part Propertiesの色設定ボタン、PChannelのスピン、余白には原版との差が残る。Windowsの再試験と音響録音・聴取は未実施。次は図44・45のピックアップだけを一括解除する操作を照合する。
