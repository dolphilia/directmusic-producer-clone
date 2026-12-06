# Export Audioの範囲フォーム

2026-12-01（日本時間）。段階2。Export Audioの本文、ラベル、枠、Sample rate、Choose FileとCancelを専用Reskiaビューで描き、2つの時刻欄の文字と選択をAppKitへ移した。Sample rateの一覧は既存の `ClassicChoicePopup` を使う。名前入力と同じウィンドウがモーダル結果を仲介し、時刻の検証、macOSの保存パネル、バックグラウンドの書き出しを既存の処理につなぐ。[専用コンテンツ](../../apps/desktop/src/appearance/ExportRangeContent_mac.mm) · [書き出しの入口](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `afc892961f6161d53da5db6ae70cd14bef91f68746f4e1a720f9df84a6263996` |
| アドホック署名済みZIP | `49eb85ef37a8159653e9a8e59db079adc7b79d8685bfe1b305e02f19cf659926` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Secondary Slots.pro` | `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010` |
| 生成後の入力 `Embedded-before.sgp` | `e12059852ae2c3749770d91345f3ee3ae6518c9fde508d0dabeac3371b07ee1c` |

先行候補はCompose Chordsを移した `1f088336…`。新候補を空の場所へ展開し、arm64と `codesign --verify --deep --strict`、専用面のコンパイル依存にJUCEヘッダーを含まないことを確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補と依存](../../local/juce-retirement-dec01/export-range-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/export-range-final-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/export-range-compat-ctest.log)

Command＋Option＋Eでフォームを開いた。先行候補の `Host.sgp` は0〜24576 ticks、生成後の `Embedded-before.sgp` は0〜6144 ticksを表示し、Sample rateは48000だった。新候補でStart、End、Sample rate、Choose File、CancelのTab順、Shift＋Tab、Cancelの押下を確認した。Sample rate一覧で44100へ移動してEscを押すと48000を保持し、再び一覧を開いて選択すると44100になった。英語2×で一覧の大きさと画面座標は先行と一致した。Startが−1または小数のときは範囲・整数の警告を表示し、Project一式を保持した。[先行画面](../../local/juce-retirement-dec01/export-range-baseline-en/) · [Tabと診断](../../local/juce-retirement-dec01/export-range-cancel-en2-final/) · [入力エラー](../../local/juce-retirement-dec01/export-range-invalid-en2/)

和音生成後の `Embedded-before.pro` で768〜5376 ticks、44100 Hzを選び、macOSの保存パネルで出力先を指定した。日英2×で得たステレオ16-bit WAVは先行候補と全バイト一致した。独立した読取で132,300フレーム、非ゼロ102,642フレームを確認した。書き出し前後のProjectと参照ファイルは全バイト一致した。[先行の出力](../../local/juce-retirement-dec01/export-range-reference-valid-en2/) · [英語での出力](../../local/juce-retirement-dec01/export-range-valid-en2/) · [日本語での出力](../../local/juce-retirement-dec01/export-range-valid-ja2/) · [WAVの照合](../../local/juce-retirement-dec01/export-range-final-candidate/wav-verification.json)

388×299 ptの本文は2行で、行ごとの字形上端は先行と一致した。未編集のStart欄の字形上端は英語2×で先行より8画素上だった。フォームと診断PNGの比較領域427,056画素は、各RGB成分差が最大1だった。[本文の比較](../../local/juce-retirement-dec01/export-range-cancel-en2-final/description-comparison.json) · [時刻欄の比較](../../local/juce-retirement-dec01/export-range-cancel-en2-final/field-comparison.json) · [診断の画素差](../../local/juce-retirement-dec01/export-range-cancel-en2-final/diagnostic-comparison.json)

日英1×でTabとCancelを確認した。初回のサーフェス生成失敗ではAppKitで状態を表示した。同じ画面の2×→1×→2×で生成に失敗した場合は直前のフレームを保持し、復旧後は比較領域427,056画素が全て一致した。Compose ChordsとTreeのRenameの英語2×でTab、取消し、Renameの事前選択を再試験した。[英語1×](../../local/juce-retirement-dec01/export-range-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/export-range-1x-ja/) · [初回失敗](../../local/juce-retirement-dec01/export-range-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/export-range-resize-en/) · [Compose Chordsの回帰](../../local/juce-retirement-dec01/export-range-compose-regression-en2/) · [TreeのRenameの回帰](../../local/juce-retirement-dec01/export-range-tree-regression-en2/)
