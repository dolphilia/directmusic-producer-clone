# Edit VelocityとQuantizeの親フォーム

グループ枠、ラベル、スピン、チェック、ラジオ、ボタンをReskiaの専用面に移し、AppKit窓と数値入力を接続した。ボタンと選択部品の入力・AX、モーダル状態と編集コマンドは既存のホストが担当する。Quantizeの分割欄は、受入済みの欄と一覧を引き継いだ。[実装](../../apps/desktop/src/editors/NoteBatchDialog.cpp) · [分割欄の受入](macos-juce-retirement-quantize-divisions-2026-12-01.md)

英語1280 pt・2×の試験は、アドホック署名済みarm64 ZIP `9ebe58b2f20652b957774924c8ac00db1ea8b95a7e914d9401b48d94e8160447` を新規展開し、署名を検証した候補で実施した。実行ファイルのSHA-256は `145bb5ef7017f7077bdff9698c532fe251703e4c6ce8442dca83e3b5adda105f`。標準160件、比較構成159件のCTestが通過した。[ハッシュ](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/sha256) · [標準CTest](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/compat-ctest.log)

`Batch Study.pro`（`ed649b85741bf9bef9deb063796fbcda3a0173ba445120bf10edb4987639b487`）を複製し、Treeから作業対象を開いた。

- **Quantize。** Control＋Qで開き、24候補と音価記号、Esc後の分割欄へのフォーカス、キーでの選択と親フォームの取消しを確認した。分割を2、All Parts、Start Time(s)とDuration(s)、Strengthを33にして確定した。Undo、Redo、保存と別起動で分割2・Strength 33を照合した。変更後のSGPは先行と全バイト一致した。[操作、画面とAX](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/quantize-en2-retry/) · [比較ハッシュ](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/quantize-en2-retry/comparison.sha256)
- **Edit Velocity。** Control＋Lで開き、選択音なしでSelected Notesが無効になること、Offsetへの `-5` 入力、TabとShift＋Tabによる2欄の移動、上キーで `-4` への更新、Escと記録の保持を確認した。All PartsのLimit Rangeで90〜80の場合はOKが無効、85〜85ではReturnで確定した。Undo、Redoと別起動を照合した。保存したSGPは先行の6音を85へ変更した結果と同じSHA-256だった。[操作、画面とAX](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/velocity-en2/) · [比較ハッシュ](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/velocity-en2/comparison.sha256)

両方の保存SGPを個別に開き、0〜9,216 tickを48 kHzで書き出した。QuantizeのWAVは先行と全バイト一致した。VelocityのWAVと先行記録のSHA-256は一致した。上記の画面操作は音声デバイスを開かない診断条件で実施した。[音声の先行比較](macos-reskia-batch-warnings-2026-11-29.md)

## 診断と実機再演奏

診断入口 `--snapshot-note-batch` を追加し、展開候補 `82b417d1e4569c00eae75de1b01377d274293b7007088cff1d9b3a60c1deb25d` で再試験した。アドホック署名済みarm64 ZIPのSHA-256は `862c01bb6acbdd3072c8c4f68ed9086eaa0c8d730444dfa33a36dd445e82f256`。標準160件・比較構成159件のCTestを確認した。[候補](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/diagnostic-sha256)

日本語900 pt・1×のVelocityで初回失敗時のAppKit状態表示のログ、復旧した436×185 pxの診断PNGと編集・保存を確認した。英語1280 pt・2×のVelocityで2×→1×→2×と切り替え、失敗時の直前フレーム保持と復旧後の編集を確認した。Quantizeは日本語900 pt・2×と英語1280 pt・1×で先行と同じ保存SGPになった。英語2×のQuantizeではStrengthのAXロールが `AXTextField` になり、各操作部品のAX矩形は先行と一致した。[初回と診断PNG](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/velocity-diagnostic-ja1/) · [倍率往復](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/velocity-resize-en2/) · [日本語2×](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/quantize-final-ja2/) · [英語1×](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/quantize-final-en1/)

保存した素材を通常起動の48 kHz Core Audioで再演奏し、Velocityでピーク0.0209362、Quantizeで0.0153339、両試行で初回停止・再演奏後の停止はともに0だった。同じ候補の範囲WAVは先行と同じハッシュだった。物理ディスプレイ間の移動と音響録音・聴取は統合試験へ引き継ぐ。[VelocityのWAVと実機ログ](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/velocity-final-audio/) · [QuantizeのWAVと実機ログ](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/quantize-final-audio/)

## 文字と枠の再調整

グループを先行と同じ1本の罫線にし、ラジオの印と文字を縦中央に揃え、文字幅と無効数値の色を調整した。展開候補 `f52b46b5fa25fef415e44e9b999a8ef05031af8d66a4712a4633a062a932661a` の署名を検証した。arm64 ZIPのSHA-256は `76de897e06706f74af1c70ba2e744fda9a2b20cd3d3ab77ca8d0fd48b878ef11`。標準160件・比較構成159件のCTestが通過した。[新規展開候補](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/aligned-sha256) · [標準CTest](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/aligned-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/aligned-compat-ctest.log)

タイトルバーと下隅を避けて先行画面と比較した。Velocityの英語2×は313,920画素中11,001画素に差があり、直前候補から21,528画素減った。Quantizeの英語1×は81,532画素中4,299画素に差があり、直前候補から3,950画素減った。文字・輪郭に差が残り、操作部品の矩形は保持した。Velocityの日本語1×の診断と初回失敗、英語2×の倍率往復を再試験した。Quantizeの英語1×／2×を再試験した。保存SGP・範囲WAVのハッシュと実機48 kHzのピーク・停止は先行と一致した。[Velocityの日本語1×](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/velocity-aligned-ja1/) · [Velocityの英語2×](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/velocity-aligned-en2/) · [Quantizeの英語1×](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/quantize-aligned-en1/) · [Velocityの再演奏](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/velocity-aligned-audio/) · [Quantizeの再演奏](../../local/juce-retirement-dec01/note-batch-parent.JWmycX/quantize-aligned-audio/)
