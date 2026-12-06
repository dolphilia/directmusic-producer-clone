# PropertiesのスピンとStyle Seedボタンの描画

Propertiesの数値スピンを共用のReskiaスピンへ揃えた。専用の親面が描く場合は親面だけを使う。Seed VariationsのGenerate New SeedとEdit Seedの文字・無効時の陰影もReskiaで描く。[Properties](../../apps/desktop/src/editors/ProducerProperties.cpp) · [共用ボタン描画](../../apps/desktop/src/appearance/ClassicButtonPaint.cpp)

署名済みarm64展開実行ファイルは `8c123f077d0ac373df4d0165a1f45173afba804cec0832e041705d4679eedef6`、ZIPは `e9dd6072fca7a287bb8137edd8622911ae20d8ab97e630803f407c108769c811`。標準ReleaseのCTest 160件と比較構成159件が通過した。[候補とCTest](../../local/juce-retirement-dec01/appkit-properties-spin-seed-signed.rAhq2y/)

- 英語2×の `Project2.pro` でSeedの無効・有効を切り替え、両ボタンの表示とAX状態を確認した。ボタン部分19,980画素の先行との差は無効2,694画素、有効2,023画素で、表示上の枠・文字と各状態を画像で照合した。値4,294,967,295を確定して別起動し、保存SGPが先行 `c8ba20a6…` と全バイト一致した。SHA-256は `c9b5e7a03f461bbd3c37fc9f21426e2350d5a5b73f201e14e7dbae357bf1bce1`。[Seedの表示・入力・別起動](../../local/juce-retirement-dec01/appkit-properties-spin-seed-proof.l7yx3XvW/seed-candidate-en2/) · [画素差](../../local/juce-retirement-dec01/appkit-properties-spin-seed-proof.l7yx3XvW/seed-button-pixels.txt)
- `Transport.pro` ではInfiniteを外し、Repeatを0→1→2に変更した。Music Time開始の小節1→2をスピンで確定し、Undo／Redo・保存と別起動を照合した。保存SGPのSHA-256は `ba21b21c00198746ca6a424c282b4234ba91c60013078f498e599bb446bf2890` で先行と一致した。別起動の固定範囲WAVも全バイト一致し、48 kHzの96,000フレームに有音を確認した。[Loopのスピンと履歴](../../local/juce-retirement-dec01/appkit-properties-spin-seed-proof.l7yx3XvW/loop/candidate-spin-en/) · [固定範囲WAV](../../local/juce-retirement-dec01/appkit-properties-spin-seed-proof.l7yx3XvW/loop-range-audio.json)

標準候補の `ProducerProperties.cpp` のGraphics直接参照が0件になった。再リンクの `__TEXT,__text` が展開候補と一致し、JUCE Graphicsのシンボル行は885→872に減った。リンク入力は `juce_graphics` 18、`juce_gui_basics` 5。候補253件と証拠317件をCT2000X8へ保管し、全ファイルのハッシュとバンドルの署名を照合した。[リンク監査](../../local/juce-retirement-dec01/appkit-properties-spin-seed-proof.l7yx3XvW/linkage/summary.json) · [保管台帳](../../local/external-storage/juce-retirement-properties-spin-seed-2026-12-04.tsv)
