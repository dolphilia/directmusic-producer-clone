# Remap PChannelのフォーム

標準ReleaseのRemap PChannelをAppKit窓に移した。背景、元PChannelと開始位置のラベル、グループ枠、スピン、OK／CancelをReskiaで提示する。宛先PChannelの入力と読取り専用チャンネル名はAppKitフィールドを使う。数字キー、10桁制限、スピン、Tabと確定・取消しを既存のMuteイベント編集へつなぎ、範囲外の値は既存の警告に渡す。入力欄からJUCEのボタンへフォーカスを移す間は、AppKitの入力欄を選び直さないようにした。[実装](../../apps/desktop/src/editors/Timeline.cpp) · [Muteレーンの先行受入](macos-juce-retirement-mute-row-2026-11-30.md)

## 候補と表示

比較実行ファイルは `d1048935fe18fac3fe499439f51bb183982280be938a20d826c685caf6414499`。標準Releaseはアドホック署名済みarm64 ZIP `3050cfd87b0331c4f1659dc7ddeb511d04cfeb28fff819a3abd94420965fdd39` を新規展開して署名を検証した。実行ファイルのSHA-256は `f974c91c7d818939162b7b49820f49b2d2e1396972466713ac2fbd65054b22ac`。標準160件と比較構成159件のCTestが通過した。[展開候補](../../local/juce-retirement-dec01/timeline-dialog-parents-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/timeline-dialog-parents-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/timeline-dialog-parents-final-compat-ctest.log)

`Event Track Study.pro`（`e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`）と `Segment1.sgp`（`6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`）を複製した。横TimelineのMuteを展開し、PChannel 2の第2小節第2拍で右クリックし、Remap PChannelを開いた。英語1280 pt・2×の窓は先行と同じ343×150 pt。タイトルバーを除いた初期表示の差は167,384画素中5,897画素で、数値欄のフォントと選択、ラベル、ボタン輪郭に差があった。入力欄は `AXTextField`、チャンネル名は値付き `AXStaticText`。スピンとボタンの矩形は先行と一致した。[先行の画面](../../local/juce-retirement-dec01/mute-remap-reference-full-en2/) · [新候補の画面](../../local/juce-retirement-dec01/mute-remap-final-en2/) · [画素比較](../../local/juce-retirement-dec01/mute-remap-parent-pixels.txt)

## 操作・保存と音声

英語1280 ptと日本語900 ptの1×／2×で、数値欄の上矢印、増加スピン、TabでOK／Cancel、CancelへのReturn、宛先0の警告を確認した。宛先6を入力してReturnで確定し、Undo／Redoと別起動を照合した。変更されたファイルは `Segment1.sgp` 1件。すべての条件の変更ファイルは先行と全バイト一致し、SHA-256は `7d6ccdb616e5105dfc8af7b21208e936d06840ea8e2e66e5593b71edd6f7d9c5` だった。独立RIFF検査ではPChannel 2の3,840〜4,608 tickを消音からPChannel 6へ切り替え、他の消音・再割当イベントを保持した。[英語1×](../../local/juce-retirement-dec01/mute-remap-final-en1/) · [日本語1×](../../local/juce-retirement-dec01/mute-remap-final-ja1/) · [日本語2×](../../local/juce-retirement-dec01/mute-remap-final-ja2/) · [RIFF検査と音声結果](../../local/juce-retirement-dec01/mute-remap-parent-audio/report.json)

保存SGPから0〜11,520 tickを書き出した48 kHz・ステレオのWAVは、両候補で360,000フレーム、SHA-256 `21afdd68e7116aee78859f9ac3e833490fc631481887cb9b80d03232273addbc` で一致した。実機48 kHzのCore Audioは同じ保存SGPでDLSの発音、Stop、再演奏を確認した。両候補のピークは0.0976743、両Stopは0だった。音響録音・聴取と物理画面間の倍率移動は全体受入に引き継ぐ。[固定範囲WAVと実機再演奏](../../local/juce-retirement-dec01/mute-remap-parent-audio/report.json)

## 診断と復旧

`--snapshot-mute-remap` で英語2×のAppKit窓内容686×244 pxを採取した。 `PRODUCER_MUTE_REMAP_FORM_SURFACE_FAILURE=initial` では初回にAppKitの状態表示を採取し、再描画後に編集した。 `resize` では開いたまま2×→1×→2×と往復し、直前のReskiaフレームを保持するログを確認した。両条件とも復旧後の保存と別起動は通常試行と一致した。[診断PNG](../../local/juce-retirement-dec01/mute-remap-diagnostic-en2/) · [初回失敗](../../local/juce-retirement-dec01/mute-remap-fault-initial-en2/) · [倍率往復](../../local/juce-retirement-dec01/mute-remap-fault-resize-en2/)
