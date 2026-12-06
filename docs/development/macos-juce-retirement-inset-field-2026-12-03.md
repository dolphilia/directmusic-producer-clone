# 共用入力欄の枠

標準の `ProducerInsetTextEditor` で、上・左・下の枠をReskiaへ移した。編集欄は従来の文字入力とフォーカスを扱う。枠の色と描画命令は、Reskiaの数値フォームと共用する。個別の画面が直接呼ぶ旧枠の描画は台帳の残件に引き継ぐ。[入力欄の枠](../../apps/desktop/src/appearance/ProducerLook.cpp) · [共用の枠描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

先行は `8f558d3c…`。展開候補の実行ファイルは `bfc346a705e3bbf9daadf960fa80dfa1fb85c5349380fafe70a9535edafca824`、ZIPは `8fc17502e6280ef01ecc69064423726f92a2a7163b9d1de7675b607a5e52376d`。標準160件と比較159件のCTestが通過し、候補253ファイルと証拠99ファイルを保管先と照合した。[保管台帳](../../local/external-storage/juce-retirement-inset-field-2026-12-03.tsv)

- 両候補の英語2×でCurrent Tempoを選択し、131.25 BPMを入力、Returnで確定、保存して別起動で復元した。日本語1×では枠の初回障害を発生させ、同じ起動で選択と入力ができ、保存値を別起動で復元した。試験後に2×へ戻した。3試行の保存SGPは同一で、SHA-256は `29dd4e990d911f1e2295ecc69d1530527ffc522015f0a5c1d4b4904ac6e12af8` だった。
- MIDI/Performance Optionsで入力欄を表示し、SoundFont Browseの取消しから同じフォームに復帰した。再度Browseから選択し、OK後の設定XMLに選択パスが保存されたことを確認した。
