# 横TimelineのStyle参照を直接描画

2026-11-30。英語1280 pt・Retina 2×。先行展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`、試作のarm64実行ファイル `eb732de688ee95f04d3991b83395e398fbe4447cd4006584ecd9b225206dc6ee`。試作はアドホック署名済みZIP `ffa05ff4963190088c302a5c275deedcf113c0f72972a1f5473434230b9b2e38` を空の場所へ展開して署名を検証した。 `S4 Integration.pro`（`9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a`）、`External.sgp`（`ed93b2921a159ff9b2c62aa6e89f32db9aec8cd0f024b9fee5dcf0f6ab5e0c64`）、UI設定（`a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`）を別々に複製した。試作はAppKit窓とReskia部品の設定に `PRODUCER_NATIVE_SEQUENCE=1`、`PRODUCER_NATIVE_STYLE_ROW=1` を加え、音声デバイスを切り離した診断条件で両候補を比較した。[基準と音声診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

Styles行の拍線・選択と参照名、スクロールに応じた継承ラベルを専用NSViewから提示する。見出しとStyle Propertiesの入力・一覧を既存ホストに接続した。TreeからExternalを開き、Styles行の `(328,315)` ptでF11。Relative Style 4/4の参照候補を開いてEscで戻ると、第1小節の同じ参照を表示した。Measureを1→2へ変更し、Undoで元のSGPと全バイト一致、Redo・保存・別起動で第2小節の `(429,315)` ptから同じ参照とMeasure 2を確認した。[既存の操作と再演奏](reconstruction-gui-style-track-2026-11-12.md) · [参照行の描画](../../apps/desktop/src/editors/Timeline.cpp)

両候補の保存SGPは `a729b83895e1e003ce51453c7273365d30e05c92c0bf8e4c8cf324c930be648f`。独立RIFF読み取りでは `sttr/strf/stmp` の時刻だけが0→3072 tickに変化した。他のトラックと参照データを保持した。Styles行の23,100画素でRGB差は基準・Redoで868、選択・確定・別起動で871。比較した背景と罫線の範囲は一致した。通常操作でExternalを選んだ後の専用PNGは `b0b3965d620c015168e69da82ef7e339a757d9e71748fa84b41ae04750be82f6`。

両候補でTreeからExternalを選択し、File → Export Audioから0〜6144 tickを書き出した。48 kHz・ステレオ192,000フレームで、編集前の各WAVは `21a94216256a156275d5ced48c3c4959327af71bff68b49523d2967b264cacdc`、編集後の各WAVは `6f55aece3a2ecd9e53c0daaa3b1685acf2527fe1c0f4e5c89ac73b79a132f25f`。実機Core Audioでの切替、欠落参照、同じ行に複数の参照がある場合の継承表示は引き継ぐ。

試作のReleaseで全160 CTestが成功した。記録は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-style-row/`、`style-row-tests/s4-*/{edit,reopened,export}/`、`style-row-tests/{verified,pixels,gui-wav}.json`。
