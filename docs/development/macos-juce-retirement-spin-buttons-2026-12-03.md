# 共用スピンボタンの描画

標準の `ProducerSpinButton` の枠、上下の矢印、押下・無効・フォーカスをReskiaへ移した。既存の数値フォームと共通の描画を使い、値の変更、Space、AXは既存のボタンが扱う。親がまとめて描くフォームでは親の面に表示する。[共用スピンの表示](../../apps/desktop/src/appearance/ProducerLook.cpp) · [矢印と枠](../../apps/desktop/src/appearance/PropertyFrame.cpp)

先行は `ec5d86b4…`。展開候補の実行ファイルは `8f558d3c585b3b9e4d34b75fe3564318ef9016c6e34cd211534d74f6745ff2c8`、ZIPは `8cacb0943c472cb528bab6fe7d33e29c6abb4e3c59656dccd64a816393edf2aa`。標準160件と比較159件のCTestが通過した。候補253ファイルと証拠87ファイルを保管先と照合した。[保管台帳](../../local/external-storage/juce-retirement-spin-buttons-2026-12-03.tsv)

- 両候補の英語2×でCurrent Tempoをマウスで120→121→120 BPMと変更し、TabでフォーカスしてSpaceで121 BPMにした。Undo／Redo、保存と別起動の表示を照合した。先行にあった `Spin buttons — JUCE drawing` の記録が新候補では消えた。
- 日本語1×で初回のサーフェス障害を発生させ、同じ起動で上下スピンを操作して保存・別起動した。試験後に2×へ戻した。英語の両候補と日本語の保存SGPは全バイト一致し、SHA-256は `88fcdb7fd815017d3665efcfb7126275876851a2dda2cf9d7a813ec7f263cce5` だった。
- 新候補で保存後のProjectを48 kHz Core Audioで再演奏し、初回8,894、合計31,612の発音フレームと2回の停止ピーク0を確認した。
