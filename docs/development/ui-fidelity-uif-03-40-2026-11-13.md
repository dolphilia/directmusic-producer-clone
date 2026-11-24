# UIF-03-40 第2 Sequence Partだけに追加範囲があるときのSegment Length

## 原版と比較条件

図37はPChannel 1の展開されたピアノロールと、PChannel 2の折り畳まれたSequenceを表示する。第2 Partだけにピックアップ1・追加3があり、第1 Partの左側は格子のない灰色のグラデーション。第1 PartのCC要約は第1小節から始まる。図38のSegment LengthはClocktime 8秒・4小節、Extension bars 3、Display pick-up barオン。値を編集せずOKした後、図39の第1 Partは0・0で、Windowsの観測本文によると両Partの設定とSGPが一致した。本文が参照する原版SGPの実体は手元のcheckoutにない。[観測本文](../../legacy/windows/docs/analysis/original-gui/seg-10-length-pickup.md#2つの-sequence-part-での表示と反映) · [図37](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-37-mixed-editor.jpg) · [図38](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-38-mixed-zero-first.jpg) · [図39](../../legacy/windows/docs/analysis/original-gui/figures/seg-pickup-39-unchanged-ok.jpg)

UIF-03-39の格子解除後の保存を複製した。macOS 15.6.1のRelease、Retina 2倍、1280×828 ptと900×828 pt、子窓最大化、初期倍率96 pt／小節、停止中で比較した。Macの編集カーソルは先頭から操作を始めた。[比較用設定](../../local/evidence/ui-fidelity/UIF-03-40/prepare.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-40/original.sha256)

## 修正とGUI照合

EditのAdd Sequence Part(s)…で空きPChannel 2を作成し、F11からPartのChangeを開いた。追加0・ピックアップオフを追加3・オンにして確定。修正前からLengthは3・オンを表示し、無変更のOK後も両Partの保存内容は一致した。第1 Partの左側は白く、CC要約の文字は鍵盤の直後から表示されていた。表示中のPartの格子より左に余白がある場合は、そこに灰色から白への縦グラデーションを描き、CC要約はそのPartの格子の先頭に揃えた。[Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp) · [原版と修正後の比較（上が原版）](../../local/evidence/ui-fidelity/UIF-03-40/grid-comparison.png)

修正版で第1 Partの本体4小節、青いB4・C5・B4、左の格子のない領域、右の白い領域を確認。第2 Partはピックアップ1小節と追加3小節の格子を持ち、900 ptでは横スクロールバーを右端に移して追加範囲の末尾まで表示した。狭幅では1 Partの開始画面も採取し、ピックアップがないときは第1小節が鍵盤端に揃うことを確認した。[通常幅](../../local/evidence/ui-fidelity/UIF-03-40/fixed-grid-after-ok.jpg) · [狭幅](../../local/evidence/ui-fidelity/UIF-03-40/narrow-grid-after-ok.jpg) · [横スクロール右端](../../local/evidence/ui-fidelity/UIF-03-40/narrow-scroll-end.jpg) · [1 Partの対照](../../local/evidence/ui-fidelity/UIF-03-40/narrow-one-part.jpg)

Segment LengthでClocktime 8秒・4小節、追加3・ピックアップオンを確認。1280 ptはクリック、900 ptではEscで閉じて再表示し、Returnで無変更のOKを確定した。確定後にPartを個別に開き、第1 Partは0・0、第2 Partは3・1と確認した。別プロセスでも両Partを確認し、無変更の確定と再保存を繰り返した。[別起動のLength](../../local/evidence/ui-fidelity/UIF-03-40/fixed-length.jpg) · [第1 Part](../../local/evidence/ui-fidelity/UIF-03-40/fixed-first-after-ok.jpg) · [第2 Part](../../local/evidence/ui-fidelity/UIF-03-40/fixed-second-after-ok.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-40/accessibility.json)

## 保存・再演奏と受入

SGPとPROは、各複製で無変更OKの前後に全バイト一致した。SGPは両幅・別プロセス間でも一致し、UIF-03-39から引き継いだ11個のRIFF末端チャンクはすべて同じ。追加分はPChannel 2を宣言する空のSequenceトラックで、Macの `qExB` は第2 Partだけに追加3・ピックアップ1を保持する。3音の実開始0・2112・9984 ticks、長さ191 ticks、音楽長12288 ticks、参照時間長80000000（100 ns単位）を確認した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-40/verification.json)

別プロセスでPlay From Startを実行し、48 kHzのCore Audio callbackで20061非ゼロフレーム、12288 ticks・8.000秒での自然終了を確認した。本体範囲WAVは1 Partの対照と全バイト一致。SMFは第2 Partに対応する空のトラックが増え、テンポ・拍子と3音を含む既存トラックは一致した。Releaseの構成・ビルド、CTest 144件、候補ZIPの整合性と収録実行ファイルの一致を確認した。[Core Audioの結果](../../local/evidence/ui-fidelity/UIF-03-40/callback.json) · [範囲WAV](../../local/evidence/ui-fidelity/UIF-03-40/body.wav) · [SMF](../../local/evidence/ui-fidelity/UIF-03-40/mixed.mid) · [CTest](../../local/evidence/ui-fidelity/UIF-03-40/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-40/release-archive.sha256)

図37〜39の格子・追加範囲表示と無変更の確定を受入。第1 Partの灰色の領域は図37の縦方向の色変化を基に近似した。Part Propertiesには原版の色設定ボタンとPChannelのスピンの描画に差が残り、ステータスのOffsetはクリック条件が異なる。Windowsでの再試験、音響録音・聴取は未実施。次は第1 Partに正の追加小節数を設定し、図40・41のダッシュ表示と無変更OKを照合する。
