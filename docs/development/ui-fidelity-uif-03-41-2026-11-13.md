# UIF-03-41 両Sequence Partで正の追加小節数が異なるときのダッシュ表示

## 原版と比較条件

図40では第1 Partは追加4・ピックアップなし、第2 Partは追加3・ピックアップ1。第1 Partを選ぶと格子のない左側が淡い黄色から白へのグラデーションになり、追加4小節の格子は灰色。第2 Partの格子はピックアップから始まり、右端は第1 Partより1小節短い。図41のSegment LengthはClocktime 8秒・4小節、Extension barsは三本のダッシュ `---`、Display pick-up barはオン。Windowsの観測本文では無変更のOK前後で両Partの設定とSGPが一致した。参照先の原版SGP `201-crossed-settings-Segment1.sgp` は手元のcheckoutにない。[観測本文](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#2つの-sequence-part-での表示と反映) · [図40](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-40-crossed-editor.jpg) · [図41](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-41-mixed-dashes.jpg)

UIF-03-40の保存を複製した。macOS 15.6.1のRelease、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、初期倍率96 pt／小節、停止中。第1 Partを選んでF11からPartのChangeを開き、追加を0から4に変更した。Macのカーソルは先頭から操作を始めた。[比較条件](../../local/evidence/ui-fidelity/UIF-03-41/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-41/original.sha256)

## 修正とGUI照合

修正前から、無変更のOKは両Partの設定を保持した。原版に合わせ、正の値が混在するときの表示を四本から三本のダッシュに変更した。表示、フォーカス離脱時の正規化、確定時の比較で同じ表示文字列を使う。選択中のPartに格子のない左余白があれば淡い黄色から白に描画し、展開したPartの追加範囲のヘッダーはピックアップの有無にかかわらず灰色にした。[修正前のLength](../../local/evidence/ui-fidelity/UIF-03-41/baseline-length.jpg) · [Lengthの比較（左が原版）](../../local/evidence/ui-fidelity/UIF-03-41/length-comparison.png) · [ダッシュ表示](../../apps/desktop/src/editors/SegmentCreation.cpp) · [Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp)

両幅で、Lengthを開いた時点のダッシュ、ピックアップオン、Clocktime 8秒・4小節を確認。通常幅はOKをクリックした。狭幅はEscで閉じ、再表示後にTabで次の欄へ移動してReturnで確定した。両PartのPropertiesを開き直すと、第1 Partは4・0、第2 Partは3・1だった。通常幅で追加範囲の右端が1小節分異なることと3音の位置を画像で照合した。狭幅でも格子と3音を確認し、横スクロールで追加範囲を表示した。[修正前の格子](../../local/evidence/ui-fidelity/UIF-03-41/baseline-grid.jpg) · [格子の比較（上が原版）](../../local/evidence/ui-fidelity/UIF-03-41/grid-comparison.png) · [狭幅の確定後](../../local/evidence/ui-fidelity/UIF-03-41/narrow-grid-after.jpg) · [狭幅の横スクロール](../../local/evidence/ui-fidelity/UIF-03-41/narrow-right.jpg) · [第1 Part](../../local/evidence/ui-fidelity/UIF-03-41/fixed-first-after.jpg) · [第2 Part](../../local/evidence/ui-fidelity/UIF-03-41/fixed-second-after.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-41/accessibility.json)

## 保存・再演奏と受入

各複製のSGPとPROは無変更OKの前後で全バイト一致。修正前・修正後の別プロセス・狭幅のSGPも全バイト一致した。UIF-03-40のSGPとの差は、第1 Partの追加4を保持する `qExB` の追加と親チャンク長の更新。第2 Partの追加3・ピックアップ1、3音の実開始0・2112・9984 ticksと長さ191 ticks、本体の12288 ticksと参照時間長80000000（100 ns単位）を確認した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-41/verification.json)

修正版を別プロセスで開いて無変更の確定と再保存を行い、Play From Startで再演奏した。48 kHzのCore Audio callbackで20061非ゼロフレーム、12288 ticks・8.000秒での自然終了、終了後のピーク0を確認した。SMFと範囲WAVはUIF-03-40の対照とそれぞれ全バイト一致。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。[自然終了の画面](../../local/evidence/ui-fidelity/UIF-03-41/fixed-ended.jpg) · [Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-41/callback.json) · [SMF](../../local/evidence/ui-fidelity/UIF-03-41/mixed.mid) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-03-41/body.wav) · [CTest](../../local/evidence/ui-fidelity/UIF-03-41/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-41/release-archive.sha256)

図40・41の格子、ダッシュ・オン、無変更の確定を受入。背景色は図40の観測を基に近似し、Part Propertiesの色設定ボタン、行高とステータス配置には差が残る。Windowsの再試験と音響録音・聴取は未実施。次は図42・43のExtension barsだけを2に変更する操作を照合する。
