# Groove Level Propertiesの数値入力

Groove Level、Groove Range、無効状態のCustomの3欄から標準の `PropertyNumberEditor` を外した。数値・スピン・Tab・フォーカス移動時の確定を既存のAppKit入力へ渡す。比較構成では旧エディターを使う。標準のGrooveのコンストラクターに旧数値部品の生成参照は0件。[共用Properties](../../apps/desktop/src/editors/ProducerProperties.cpp) · [入力のリンク監査](../../local/juce-retirement-dec01/appkit-groove-number-input-signed.VP5jeB/linkage/groove-number-symbols.json)

署名済みarm64展開候補の実行ファイルは `1f1196f642c1267064d9dcfeee7727f6cd77f18fbe91c1c5136edb770de22794`、ZIPは `87e37abae5faef8a29fdb56ef3abaecac23ea20f1dd45e6b4696197892d2121c`。標準Releaseの160件と比較構成159件のCTestが通過した。静的リンクは `juce_graphics` 18、`juce_gui_basics` 5入力だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-groove-number-input-signed.VP5jeB/)

`S4 Integration.pro` の `Embedded.sgp` を英語2×と日本語1×の別々の作業コピーで開き、数値とスピン、キーと取消し、Undo／Redo、保存と別起動を確認した。英語2×の診断PNGは782×344 px。日本語1×で描画面の初回作成失敗からの復旧を確認した。独立したRIFF検査で `cmnd` のGroove Level 80→81、保存上のRange 0→2の2バイトだけが変化した。日英の保存SGPは先行候補と全バイト一致し、SHA-256は `16d44bc31ed2e598a197f4d4129f22ae4971e41a24bf872f727bae761f52b9e6` だった。[英語](../../local/juce-retirement-dec01/appkit-groove-number-input-proof.dhP3t1/groove-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-groove-number-input-proof.dhP3t1/groove-ja1/) · [RIFF検査](../../local/juce-retirement-dec01/appkit-groove-number-input-proof.dhP3t1/riff-results.json)

保存した文書の0〜6,144 tickを書き出した。先行と候補の48 kHzステレオWAVは192,000フレームで全バイト一致した。別プロセスでのCore Audio再生は双方とも自然終了し、候補で非無音1,590,287フレーム、終了時ピーク0、配送・コールバック・期限超過の欠落は各0件だった。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-groove-number-input-proof.dhP3t1/groove-audio.log)

候補266件と検証資料156件をCT2000X8へ保管し、全件のハッシュと展開後の署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-groove-number-input-2026-12-04.tsv)
