# 浮動パレットの枠・キャプションと閉じるボタン

2026-12-03（日本時間）。共用の浮動パレットで、外枠、活性・非活性のキャプション、閉じるボタンの通常・押下・フォーカスをReskiaで描き、AppKitへ提示する。キャプションと枠は内容領域の外側を描く。閉じる操作、キーボード、ドラッグとAXは既存の窓とボタンが扱う。[浮動パレット](../../apps/desktop/src/appearance/FloatingStatusWindow.cpp)

先行arm64実行ファイルは `dfb6fd320d4c6039605bdaadf9fd53e411d770fa59281f0c27e52e4973e14727`。署名済みZIPから展開した今回の実行ファイルは `70a5f79dfeb80df7974bc81141aff1b0047b0d910791b227b462ba47c0ed66cd`、ZIPは `c510343572d4b83afa4ff64cc55de627c6563b899599c2c61988125518410227`。標準160件と比較159件のCTestを確認した。[候補のハッシュ](../../local/juce-retirement-dec01/floating-palette-signed.W67tTQ/sha256) · [標準CTest](../../local/juce-retirement-dec01/floating-palette-signed.W67tTQ/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/floating-palette-signed.W67tTQ/compat-ctest.log)

`Windows Focus Baseline.pro` でStandardを浮動にし、活性から非活性、再活性、閉じるボタンのDown／Upを照合した。英語2×の浮動枠は両候補で425×55 pt、閉じるボタンは同じ14×14 pt。キャプションの文字領域を外したグラデーションは最大3階調差、外枠・通常時のボタン・ツールバー内容は画素一致した。キャプション文字の輪郭に差があり、活性時の領域6,800画素中1,109画素で差が4階調を超えた。押下時はフォーカス点の差を記録し、中央の×を含む検査領域は一致した。別試行で `AXButton Close Standard Toolbar` にフォーカスを移し、Spaceでパレットを閉鎖した。[活性・非活性と押下](../../local/juce-retirement-dec01/floating-palette-proof.RUwCc2/final-palette-en2/) · [画素比較](../../local/juce-retirement-dec01/floating-palette-proof.RUwCc2/signed-palette-pixels.txt) · [キーボードでの閉鎖](../../local/juce-retirement-dec01/floating-palette-proof.RUwCc2/final-palette-keyboard/)

Transportは浮動化から下部ドックへ戻し、399×30 ptの配置を確認した。浮動Treeでは枠・閉じるボタン・172×279 ptの本文領域が一致し、左右キーで枝を開閉できた。日本語900 pt・1×では枠とボタンの初回作成障害を注入して再描画後に閉鎖した。各操作の前後で作業コピーのProjectと子文書は一致した。[Transportの再ドック](../../local/juce-retirement-dec01/floating-palette-proof.RUwCc2/final-transport-en2/redocked.layout.json) · [浮動Tree](../../local/juce-retirement-dec01/floating-palette-proof.RUwCc2/final-tree-en2/) · [日本語1×と復旧](../../local/juce-retirement-dec01/floating-palette-proof.RUwCc2/final-palette-ja1-initial/)

署名済み候補257ファイルと検証資料317ファイルをCT2000X8へ保管し、転送元と各ファイルのハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-floating-palette-2026-12-03.tsv)
