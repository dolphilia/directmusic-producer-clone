# Compose Chordsのseed入力

2026-12-01（日本時間）。段階2。名前入力の共用面を `TextEntryContent` とし、Compose Chordsを接続した。Chordmap名を含む本文の高さをReskiaの段落計測で求める。seed欄の入力とAXはAppKitが扱い、同じコマンドが値を検証して和音を生成する。[共用コンテンツ](../../apps/desktop/src/appearance/TextEntryContent_mac.mm) · [Compose Chords](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `1f088336949d69f341feb3e99e1607bb5baaa05038ccbf85c03de68dda6e96ec` |
| アドホック署名済みZIP | `891094835892fae6aeef7f2243a1be9cb144252fed421f4a6647138067c64cd8` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Embedded-before.pro` | `cf28ec0df24e8ebaa6aa15d75971b2be98759a76ebfabde858af208c03aef72b` |
| 入力 `Embedded-before.sgp` | `a55f1b0bcfce28fdcea54f409e9db7c9ba4fcc6df0806828d45913f95e0702b3` |

先行候補はTreeのRenameを移した `9cf932d6…`。新候補を空の場所へ展開し、arm64と `codesign --verify --deep --strict`、専用面のコンパイル依存にJUCEヘッダーを含まないことを確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[候補と依存](../../local/juce-retirement-dec01/compose-seed-candidate/) · [標準CTest](../../local/juce-retirement-dec01/compose-seed-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/compose-seed-compat-ctest.log)

`Embedded-before.pro` のSignposts行でCompose Chordsを開き、Chordmap1入りの本文と既定値0、SeedとComposeへのTab、Escでの取消しを日英1×／2×で確認した。英語2×では `-1` と `4294967296` が警告を出し、続けて保存しても入力と全バイト一致した。350×199 ptの画面で本文は先行と同じ2行で、それぞれ字形の上端が一致した。未編集のseed欄では字形の上端が先行より8画素上だった。画面と診断PNGでは249,832画素の各RGB成分差が最大1だった。[先行画面](../../local/juce-retirement-dec01/compose-seed-baseline-en/) · [Tab・Esc・診断](../../local/juce-retirement-dec01/compose-seed-cancel-en2/) · [英語1×](../../local/juce-retirement-dec01/compose-seed-1x-en/) · [日本語1×](../../local/juce-retirement-dec01/compose-seed-1x-ja/) · [範囲外](../../local/juce-retirement-dec01/compose-seed-validate-en2/)

日英2×で上限の `4294967295` を前後に空白を付けて入力した。Returnで確定後、Undo／Redo、保存、別プロセスでの再読込を確認した。保存SGPは日英と先行候補で全バイト一致し、独立読取で0、2304、3072 ticksのC、F、Gを確認した。0〜6144 ticksの48 kHzステレオWAVは先行と全バイト一致した。MacBook Proのスピーカーを使うCore Audio callbackで再演奏、DLSの計12,000発音フレームと停止時の無音を確認した。[英語の保存と演奏](../../local/juce-retirement-dec01/compose-seed-save-en2/) · [日本語の保存](../../local/juce-retirement-dec01/compose-seed-save-ja2/) · [保存・WAV・callbackの照合](../../local/juce-retirement-dec01/compose-seed-candidate/verification.json)

初回のサーフェス生成失敗はAppKitで状態を表示した。同じ画面の2×→1×→2×で生成に失敗した場合は直前のフレームを保持し、復旧後に比較領域の全画素が一致した。両試験の取消し後も入力一式を保持した。共用するNew ProjectとTreeのRenameを英語2×で再試験し、後者の事前選択を確認した。[初回失敗](../../local/juce-retirement-dec01/compose-seed-initial-en2/) · [倍率変更と復旧](../../local/juce-retirement-dec01/compose-seed-resize-en/) · [New Projectの回帰](../../local/juce-retirement-dec01/compose-seed-project-regression-en2/) · [TreeのRenameの回帰](../../local/juce-retirement-dec01/compose-seed-tree-regression-en2/)
