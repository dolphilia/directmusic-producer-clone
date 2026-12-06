# Segment Loopの数値入力

LoopのRepeat、時計時刻2欄、音楽時刻8欄をAppKitの入力とReskiaの表示へ直接つないだ。標準の生成経路から11個の旧 `PropertyNumberEditor` を外した。負数警告を閉じると、入力が保たれている元の欄にフォーカスを戻す。スピンのクリックとプロパティ全体の位置管理には既存のコンポーネントを使う。[Loopの実装](../../apps/desktop/src/editors/ProducerProperties.cpp) · [リンク監査](../../local/juce-retirement-dec01/appkit-loop-number-input-signed.eaF3QX/linkage/loop-number-symbols.json)

署名済みarm64展開候補の実行ファイルは `694039e931e4a108aa185e89b436a21f1ee1bef6bf7d58df108f16f00e9ff735`、ZIPは `dcbc35feed50a8a746f8ffbf805c49870a2a043d7057a2f3be66058eca1cdba0`。標準Releaseの160件と比較構成159件のCTestが通過した。リンク入力は `juce_graphics` 18、`juce_gui_basics` 5だった。[候補とCTest](../../local/juce-retirement-dec01/appkit-loop-number-input-signed.eaF3QX/)

英語2×の `Transport.pro` でInfiniteを解除し、Repeatの入力とスピン、Tab・Shift+Tab、音楽時刻の小節スピン、Undo／Redo、Esc、時計時刻3000.125〜5000.5 msの確定を確認した。負数の警告を閉じるとEnd欄へ戻り、Escで直前の値を復元した。日英1×の警告復帰、初回障害と2×→1×→2×の描画障害からの復旧、782×344 pxの診断PNGも確認した。素材の `Transport Proof.sgp` は `ed44bcbf652c67bbc70e2291262071edadd06b65e1ae4c1c5413a70a6908ef86`。[英語の入力と診断](../../local/juce-retirement-dec01/appkit-loop-number-input-proof.Vr131z/candidate-en/edit/) · [日本語の警告](../../local/juce-retirement-dec01/appkit-loop-number-input-proof.Vr131z/length-loop-candidate-ja-clock-warning-1x/clock-warning/) · [倍率往復](../../local/juce-retirement-dec01/appkit-loop-number-input-proof.Vr131z/scale.log)

別起動で時計時刻・Repeat 3、音楽時刻の開始小節2・Repeat 2を復元した。どちらの保存SGPも先行と全バイト一致した。時計時刻のSHA-256は `1d5a592eee79c8999d42cd0009564fbec2d71e7fb6ff7bd12abfc4876e8c8dc8`、音楽時刻は `ba21b21c00198746ca6a424c282b4234ba91c60013078f498e599bb446bf2890`。独立RIFF検査で更新箇所は `segh` のみ、時計時刻は100 ns単位で30,001,250〜50,005,000だった。[時計時刻の別起動](../../local/juce-retirement-dec01/appkit-loop-number-input-proof.Vr131z/candidate-en/reopened/) · [音楽時刻の別起動](../../local/juce-retirement-dec01/appkit-loop-number-input-proof.Vr131z/candidate-spin-en/spin-reopen/) · [RIFF検査](../../local/juce-retirement-dec01/appkit-loop-number-input-proof.Vr131z/riff-results.json)

両方式で0〜3,072 tickの範囲WAVを先行と照合し、48 kHz・ステレオ96,000フレームが全バイト一致した。時計時刻の別起動はCore Audioで非無音558,572フレームを出力して自然終了し、終了時ピーク0、配送・コールバック・期限超過の欠落が各0件だった。[音声結果](../../local/juce-retirement-dec01/appkit-loop-number-input-proof.Vr131z/loop-audio/report.json)

候補266件と検証資料590件をCT2000X8へ保管し、全件のハッシュと展開後の署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-loop-number-input-2026-12-04.tsv)
