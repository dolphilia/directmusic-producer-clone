# Wave項目と浮動窓のAppKit移行

2026-12-05。段階4・6b。標準のWave項目はWave、Loop、Performance、Variationsの本文・入力・一覧をAppKitに置き、Reskiaで描く。Wave項目、Wave Track、空表示を直接 `NativeAppKitWindow` に載せた。3状態とも埋め込みpeerを持たない。既存の配置、保存、履歴と別起動のデータ形式を使う。[Wave項目の本文](../../apps/desktop/src/editors/NativeWaveItemProperties_mac.mm) · [文書処理との接続](../../apps/desktop/src/editors/WaveEditor.cpp) · [共用窓と右下の移動領域](../../apps/desktop/src/appearance/NativeAppKitWindow_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから新規展開したarm64実行ファイル | `99ca6e6f05f94bc1d6baf063dbfbb1c54033f33a2755ade349418f2e76c2347d` |
| 署名済みZIP | `bffa058eef46e45eaa73a880004e2745335c00a7dd07d09e0572b193bc2122d5` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Layer Host.sgp` | `67b97dfb53b03e8fad5c56d68e0648c9e7b24c6f37e1533755839f53459ef0e8` |

英語1280 pt・2×と日本語900 pt・1×で、`Layer Study.pro` のTimelineからWave項目を選び4タブを開いた。Start Tickの40をEscで取り消し、25をReturnで確定した。Undoで空のPropertiesに切り替わり、Redoと別起動で25に戻った。変更は対象 `waih` の開始時刻に限られ、保存SGPは日英、先行、別起動で一致した。SHA-256は `3abf6a201b1abc85449bad94e3bbada2f78a0a8d4f24a1da4b7d812e29d0d767`。[英語の操作・診断PNG](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/signed-item-en2/) · [日本語の操作](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/signed-item-ja1/) · [別起動とRIFF検査](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/riff.json)

| 編集 | 保存値と照合 |
| --- | --- |
| Wave参照 | ChimeからPulseへ変更し、別起動でPulseを表示した。変更は対象REFの `guid` の16バイトで、先行と全バイト一致。 |
| Performance | スライダーで減衰−4.31 dBをプレビューしてから適用し、Undo／Redoで保存値を照合した。先行とのSGP一致を確認。 |
| Loop・Variations | Loop有効化、開始32 samples・終端7999 samples、Variation 2追加を個別に編集した。Variation 3は無効。3回のUndoで入力バイトに戻り、Redoでマスク3とループ端点を復元した。保存SGPは先行と一致。 |

[各保存値と独立RIFF検査](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/placement-checks.json) · [LoopとVariationの操作](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/signed-tabs-final-en2/)

Wave項目は391×274 pt、Wave Trackは391×239 ptだった。右下の入力領域を各本文の手前に置き、両方で42 pt右・31 pt下へのドラッグ、閉じるボタンとEsc、主窓へのフォーカス復帰、再表示時の位置を照合した。同一窓でTrack→項目→Trackを切り替えてもpeerは0件。Trackの減衰−48 dBとUndoを再試験した。本文の初回サーフェス作成失敗は日本語1×で復旧し、英語でEV2785をテスト用に2×→1×→2×と切り替えたときは窓の背景の直前フレームを保持して復旧した。[項目の移動](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/signed-window-en2/) · [Trackとの切替](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/signed-switch-en2/) · [倍率往復](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/signed-scaling-en2/)

固定範囲0〜6,144 tickの48 kHz、16 bit、ステレオ、192,000フレームのWAVは先行と全バイト一致した。SHA-256は `59d3b236d75059982bd91ec4f384838851708af167aac0f50d7e5c74f3a3ede7`。別起動の48 kHz Core Audioで初回23,283 Waveフレーム、停止と再演奏、両停止後のピーク0を確認した。倍率の異なる物理画面間の移動と音響録音・聴取は統合受入に引き継ぐ。[PCMとCore Audio](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-wave-proof.ZOg7to/audio-final/report.json)

標準ReleaseのCTest全160件と比較構成全159件が通過した。再リンクと展開済み候補の `__TEXT,__text` は一致し、専用描画104オブジェクトのJUCEヘッダー参照は0件だった。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-wave-corner-signpost-signed.gZOyH6/) · [外部保管台帳](../../local/external-storage/juce-retirement-wave-item-signpost-group-2026-12-05.tsv)
