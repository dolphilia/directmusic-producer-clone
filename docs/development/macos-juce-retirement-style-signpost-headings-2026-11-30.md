# Style PatternsとChordMap Signpostの見出し

2026-11-30。Style DesignerのPatterns表とChordMapのSignpost表の見出しを、共用の `NativeTableHeader` から固定ReskiaとSkParagraphで専用NSViewへ描くようにした。Patternsは行セルと見出しの異なる水平位置を保持した。Signpostは矢印、C1／C2／SP、1～7とA～Fの中央配置、上下左右のベベルを直接描く。標準Releaseでは、この2面の描画に `LookAndFeel` のヘッダー処理を呼ばない。表セル・選択・スクロール、StyleのVariation Compatibility表、ChordMapのメニューと親ビュー、従来構成側の描画は残る。[Style](../../apps/desktop/src/editors/StyleEditor.cpp) · [ChordMap](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [専用ビュー](../../apps/desktop/src/appearance/NativeTableHeader.h)

## 候補と比較素材

先行の展開実行ファイルは `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。標準Reskia Releaseの展開arm64は `7b4cb805393f69c117fbe52e0055cf0db06d8403139a097d5666badd5eea1cdf`、アドホック署名ZIPは `d88848e69fd66d1ddc67de3306e99ae994c17dfe7bf4e3686ce21bf20476461f`。空の場所に展開し `codesign --verify --deep --strict` とarm64を照合した。標準Releaseの160 CTestと従来構成Releaseの159 CTestが成功した。

| 素材 | SHA-256 |
| --- | --- |
| `Style Designer Study.pro` | `7f7735bb09569e1bf9aec6b373c615599fc91c233fd85a81f7b741f5d74dad4b` |
| `Heartland Study.stp` | `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685` |
| `Path Study.pro` | `38994adb36f3e0b99da755bf5d81f49ab831b7452df8e66d8cc9ad625fcd42eb` |
| `EditMap.cdp` | `a32143fc657d703e944b5533f44a83af3e9a6292fbe6ab2423ae015127d2859a` |

各候補に別の素材コピーを用意した。英語1280 pt・2×で `PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`、`PRODUCER_RESKIA_TRACE=1` を指定した。通常の文書入口と診断PNGを比較し、作成失敗の試行のみ `PRODUCER_TABLE_HEADER_SURFACE_FAILURE=initial` を加えた。機器列挙が応答しないため `external-audio-diagnostic/no-hardware.dylib` を同条件で注入した。実機での再演奏はCore Audioが通常起動できる環境で再試験する。[Styleの先行受入](macos-reskia-style-integration-2026-11-29.md) · [Signpostの先行受入](macos-reskia-band-narrow-integration-2026-11-30.md#signpost表のcadenceと貼り付け)

## 操作・画像と保存

StyleはTreeから `Heartland Study.stp` を開き、Patternsの7見出しとPattern Aの行選択、900 ptでの表示を比較した。900 ptで `Style1.stp` と左右に整列すると、両候補で各子窓の右端に見出しとセルがクリップされた。水平バーでの移動は横スクロールバーの移行時に確認する。1280 ptの見出し49,400画素中3,859画素でRGB値が異なり、最大チャンネル差が12を超えたのは2,783画素だった。7見出しの開始位置、背景と下罫線、行の高さを照合した。Tempoを112.00から115.50へ変更して保存し、別プロセスのTreeから同じ文書を開いて確認した。保存STPは先行候補と全バイト一致し、SHA-256は `d4571740da5ad5bad6ff3cb1ecd30fd5bfb7b492f3dc5c3c8d458c93cebb8597`。

ChordMapは既存の文書起動入口 `--open EditMap.cdp` からSignpost表を表示した。矢印、Chord列とグループ列、ボタンのヒット領域を照合した。見出し24,480画素中1,302でRGB値が異なり、最大チャンネル差が12を超えたのは903画素だった。Cadence追加、Undo／Redo、コピー・貼り付けの取消しと確定、貼り付けのUndo／Redo、保存と別起動を比較した。Cadence追加CDPは `5b0d2d71517c14117ae31d3cfcd29a8f1c7bf8bee80e1374afc3a796152a994e`、貼り付けをRedoしたCDPは `0eb73b8b42609befe5b38e8f3194b37986141512fc94164cac49faff8f2cbb3b`。先行候補の保存物と照合し、別起動でCadenceとグループの表示を確認した。

診断PNGは2×のAppKitコンテンツを採取した。初回失敗を各専用面で再現し、面名を伴う `AppKit status` をログで確認した。復帰後の見出しを画面と診断PNGで確認し、選択と文書保持を照合した。共用ビューを使うBand・狭いBand・AudioPath・Scriptを再試験し、通常時の見出し4領域は候補 `240a0405…` と画素一致した。列幅変更、スクロール、行選択、非活性のScript見出しを含むPNGも確認した。[共用ビューの前回候補](macos-juce-retirement-document-table-headings-2026-11-30.md)

編集済みの別コピーから48 kHzで範囲WAVを書き出した。Bandの0〜6144 tickは192,000フレーム、SHA-256 `c5e7eaac2ae55b81d7aece240840a638b8c3160f48a1385f40192b651a72b100`。Signpostの0〜3072 tickは96,000フレーム、SHA-256 `d6041f3892283e5babb0b1913130f08b234f80e0a59e5618c741ba270c6b9aa6`。両方で先行候補と全バイト一致し、非ゼロPCMを確認した。採取手順と比較値は `wav-compare.py` と `wav-comparison/comparison.json`。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/table-heading-tests/` の `style-{ref,special}-{style-edited,style-reopened,narrow-style,tiles}/`、`signpost-{ref,special}/{edit,reopened}/`、`style-special-failure-matrix/`、`signpost-special-failure/baseline/`、`*-special-matrix/`、`variables-special-inactive/` と `style-compat-ctest.log`。手順は `style-heading.zsh`、`style-tiled.zsh` と `signpost-heading.zsh`。候補ハッシュ、署名、CTestは隣接する `style-signpost-headings/` に収録した。

## 次の操作

先行候補で `Style Designer Study.pro` の `Heartland Study.stp` を開き、PatternsのAをダブルクリックした。`Expand Pattern Part` → `Variation Choices` からVariationページを開いた。Variation 1の選択、Variation・Mode・度数と追加条件の列が表示された。水平つまみを右へ動かすと左端はM VIIへ移り、左へ戻すとVariationに復帰した。操作は `variation-heading-scroll-baseline.zsh`、素材ハッシュ・画像・AXは `style-ref-variation-scroll-baseline/{input.sha256,variation.png,horizontal-end.png,horizontal-reset.png,*.ax}`。前後で素材の全ハッシュが一致した。

次の候補ではVariation Compatibilityの見出しを専用ビューへ接続し、同じ入口で32行の選択表示、横スクロールと文字・罫線、診断PNGと初回失敗からの復旧を照合する。続いてSettingsのKeyboard ShortcutsとToolGraphの残るセルを移す。[Variation選択表の編集条件](reconstruction-r5-pattern-roll-2026-11-11.md)
