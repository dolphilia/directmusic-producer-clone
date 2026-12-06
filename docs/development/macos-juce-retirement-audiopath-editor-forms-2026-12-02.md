# AudioPath DesignerのAdd BufferとSendフォーム

段階2。Add Buffer、Insert Send、Send Propertiesの本文、欄、ラベル、ApplyとCancelを共用 `TextChoiceContent` の専用Reskiaビューに移した。AppKitがフォーカス、AXと減衰のテキスト入力を受ける。表示用のラベルを日本語にしながら先行のAX名 `Buffer Type`、`Destination`、`Attenuation` を保持する。既存のモーダル窓は開始と終了を仲介し、選択と数値を既存のバッファ・Send編集へ渡す。比較構成は旧フォームを使う。[AudioPathの接続](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [共用ビュー](../../apps/desktop/src/appearance/TextChoiceContent_mac.mm) · [候補欄の先行検証](macos-juce-retirement-audiopath-choices-2026-11-30.md)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `de987f97007624e91622e67c61cd6627c680d1366aab2ed0217a8afffb7810b4` |
| 比較用ZIP | `61e4b8e09915257f2b69030c1561e6c7c3fa7f56086c19e5139a220f7ffd9a3a` |
| 入力位置の調整前に検証したarm64実行ファイル | `4fc69bf23dcb1d1eb29327295ec9f6f21b48673ce02ebe41be98ef706c7995ff` |
| 展開済みarm64実行ファイル | `15adb78fbfa3430bea1ce7572f3feebbcec4b37578265b86483cbd3fe6a5ab97` |
| アドホック署名済みZIP | `561e3e564b001a699c33400c763ed5ee4c35aa142808b14f00e30d0fae01e8fb` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Path Designer Proof.pro` | `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` |
| `Path Study.aup` | `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |
| `Send Arrangement.sgp` | `355b7dcdbf74a69bf0445330d39c5f5cd44f27e80147591e88bbd9d613be66e2` |
| `Studio PCM.dlp` | `33ca33ea9e968dc3d4368d418d387afb968df69f5187c0c0631954c35d94a181` |

署名済みZIPを空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。専用ビューとAppKitボタンのコンパイル依存にJUCEヘッダーは含まれなかった。標準ReleaseのCTest全160件、比較構成の全159件が通過した。[候補と描画依存](../../local/juce-retirement-dec01/audiopath-editor-parents-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/audiopath-editor-parents-final-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/audiopath-editor-parents-final-compat-ctest.log)

## 編集と保存

`Path Designer Proof.pro` の作業コピーで `Path Study.aup` を開いた。Add BufferでMono Mix-inを追加し、既存のInsert EffectからWavesReverbを追加した。最初の入力バッファのInsert Sendで `4  Stereo Mix-in` を選んだ。新候補は減衰の−10001を拒否して警告を表示し、ファイルを保持した。−450を減衰欄のReturnで確定し、保存とUndo／Redoを確認した。別起動後、Effects ListのSendをEffect Propertiesから開いた。初期減衰の表示は−600で、保存RIFFの値は−450だった。ここで `3  Stereo Mix-in` と−700に変更し、保存とUndo／Redo、別起動を確認した。[先行の操作と保存](../../local/juce-retirement-dec01/audiopath-editor-parents-reference-en2/) · [新候補の英語2×の操作と保存](../../local/juce-retirement-dec01/audiopath-editor-parents-final-full-en2/) · [新候補の日本語1×の操作と保存](../../local/juce-retirement-dec01/audiopath-editor-parents-final-full-ja1/)

独立RIFF照合で、追加したMono Mix-inはチャンネル数1、フラグ8だった。Sendの宛先GUIDと減衰−450／−700を保存値から確認した。先行候補との違いは新しいMono Mix-inのGUIDが記録された2箇所に限られた。各操作のUndoとRedoでは対応する保存ファイルに全バイトで戻った。[独立RIFF照合](../../local/juce-retirement-dec01/audiopath-editor-parents-riff.json)

## Core Audioと範囲WAV

各候補で編集・保存したAUPをPrimaryに割り当てた。組み込み先のSGPに同じAUPが1件入ったことを照合した。診断用dylibを外した48 kHz Core Audioで、先行・新候補ともPlay From Startと別プロセスからの再演奏を確認した。DLS 72,000フレーム、ピーク0.071097604930401、2秒で自然終了した。終端ピークとルーティング欠落、描画期限超過、外部コールバック欠落は0だった。0〜3,072 tickの48 kHz・16-bitステレオ96,000フレームは先行と全バイト一致した。SHA-256は `1e1f68469cedb57a57206234183e0ae399fdf6f8258332a6c0d23a9d7118c63f`。[先行のCore AudioとWAV](../../local/juce-retirement-dec01/audiopath-editor-parents-audio-reference/) · [最終候補のCore AudioとWAV](../../local/juce-retirement-dec01/audiopath-editor-parents-audio-final/) · [独立照合](../../local/juce-retirement-dec01/audiopath-editor-parents-riff.json)

## 画面、入力と復旧

実画面でAdd Bufferは英語1280 pt・日本語900 ptともに350×184 pt、Insert SendとSend Propertiesは英語350×234 pt、日本語382×234 ptだった。タイトル、候補欄、減衰欄とボタンを先行の位置に置いた。AppKitのAX矩形は欄とボタンを各辺1 pt広く報告し、初期フォーカスは点線で表示する。選択していない減衰の数値が左枠に重ならないように文字位置を調整した。減衰を編集する時はAppKitの選択色とフォーカス枠を表示する。[移行前の画面](../../local/juce-retirement-dec01/audiopath-editor-parents-baseline-en2/)

`--snapshot-project-choice` の親フォームと実画面を照合した。英語2×のAdd Bufferは257,600画素中372画素、Insert Sendは327,600画素中465画素、日本語2×のSend Propertiesは357,552画素中451画素に差があり、最大RGB差はいずれも1だった。Apply → Cancel → 候補欄 → 減衰欄のTab順と、Cancel上のReturnによる取消しを確認した。Add Bufferは候補欄からApplyに戻る。[Add Buffer診断](../../local/juce-retirement-dec01/audiopath-editor-parents-final-diag-buffer/) · [Insert Send診断](../../local/juce-retirement-dec01/audiopath-editor-parents-final-diag-send/) · [Send Properties診断](../../local/juce-retirement-dec01/audiopath-editor-parents-final-diag-edit/) · [画素の照合](../../local/juce-retirement-dec01/audiopath-editor-parents-final-pixels.txt)

`--snapshot-audiopath-choices` の三つの一覧も画面と比較した。日本語2×のBuffer Typeは116,480画素中372画素、Insert SendのDestinationは53,856画素中125画素、英語2×のSend PropertiesのDestinationは71,680画素中183画素に差があり、最大RGB差はいずれも1だった。Escで一覧を閉じると候補を保持し、親の取消し後に素材が一致した。[Buffer Type一覧](../../local/juce-retirement-dec01/audiopath-editor-parents-final-diag-popup-buffer/) · [Insert SendのDestination一覧](../../local/juce-retirement-dec01/audiopath-editor-parents-final-diag-popup-send/) · [Send PropertiesのDestination一覧](../../local/juce-retirement-dec01/audiopath-editor-parents-final-diag-popup-edit/)

`PRODUCER_AUDIOPATH_ADD_BUFFER_SURFACE_FAILURE` と `PRODUCER_AUDIOPATH_SEND_SURFACE_FAILURE` を `initial` にして、Add Bufferと両SendフォームでAppKitの状態表示を採取した。復旧後にMono Mix-in追加、Insert Send、Send Propertiesをそれぞれ確定し、保存と別起動を確認した。既定ホストの `resize` では同じ画面の2×→1×→2×で前フレームを保持した。Add BufferとSend Propertiesの親フォーム、およびBuffer TypeとInsert SendのDestination一覧は、往復後に全画素が一致した。復旧後の確定と保存、一覧の取消しも照合した。倍率の異なる物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[Add Bufferの初回失敗](../../local/juce-retirement-dec01/audiopath-editor-parents-final-initial-buffer/) · [Insert Sendの初回失敗](../../local/juce-retirement-dec01/audiopath-editor-parents-final-initial-send/) · [Send Propertiesの初回失敗](../../local/juce-retirement-dec01/audiopath-editor-parents-final-initial-edit/) · [Add Bufferの倍率変更](../../local/juce-retirement-dec01/audiopath-editor-parents-final-resize-buffer/) · [Send Propertiesの倍率変更](../../local/juce-retirement-dec01/audiopath-editor-parents-final-resize-edit/) · [Buffer Type一覧の倍率変更](../../local/juce-retirement-dec01/audiopath-editor-parents-final-popup-resize-buffer/) · [Insert Send一覧の倍率変更](../../local/juce-retirement-dec01/audiopath-editor-parents-final-popup-resize-send/)

共用ビューを使うMotif BandとAssign AudioPathの通常入口も最終候補で再試験した。候補一覧と親フォームを取り消した後の素材は入力と一致した。[Motif Bandの回帰](../../local/juce-retirement-dec01/audiopath-editor-parents-final-regression-motif/) · [Assign AudioPathの回帰](../../local/juce-retirement-dec01/audiopath-editor-parents-final-regression-assign/) · [最終候補の全GUI結果](../../local/juce-retirement-dec01/audiopath-editor-parents-final-matrix.log)
