# カスタムカーソルとHelp本文のスクロール

2026-12-03（日本時間）。カーソルのSVGをReskiaで2×の画像にし、既存のmacOSカーソル接続へプリマルチプライドRGBAの画素を渡す。ファイルや生成経路が使えない場合はOSの通常カーソルを返す。子窓メニューは既にReskiaで署名候補のSVGを直接描くため、標準構成から旧メニュー画像の生成を外した。[SVGとカーソル生成](../../apps/desktop/src/appearance/IconAssets.cpp) · [子窓メニュー](../../apps/desktop/src/Main.cpp)

先行のarm64実行ファイルは `68c6bd885836c4c467bc65a6c0d8115ff529a658d8d2e87e62839dfd1a46b08d`。署名済みZIPから展開した今回は `53f8af5f96e688ea4be66275594177808413d2a26a1cbc104ceb316f2c57b33b`、ZIPは `04a2ad28139a3bccb360c8874c02118f4e97df1d59c622e481025505d9217c87`。標準160件と比較159件のCTestが通過した。CT2000X8への転送前後で候補257ファイルと証拠306ファイルを照合した。[候補](../../local/juce-retirement-dec01/cursor-help-scroll-signed.a3HG39/) · [保管台帳](../../local/external-storage/juce-retirement-cursor-help-scroll-2026-12-03.tsv)

`Windows Focus Baseline.pro` を使い、英語2×と日本語1×でProject Treeの分割線を24 pt移動して戻し、トラック選択と子窓の最大化・復元を確認した。子窓メニューの無効項目と診断も照合した。ポインタを含む60×60 ptの実画面では、英語2×で分割線・トラック選択の画素範囲が先行と一致した。日本語1×ではトラック選択の画素範囲が一致し、分割線は先行の採取で通常矢印、今回の採取で専用カーソルが出た。ノート移動・両端のリサイズ用画像のReskia生成は同じ起動のログで確認した。[画像と測定値](../../local/juce-retirement-dec01/cursor-help-scroll-accepted.53f8af5f/proof-values.txt)

Help本文ではリサイズ領域を避けてスクロールバーの下矢印を9 pt上げた。`Count Study.pro` のF1から開き、英語2×・日本語1×とも下矢印の1クリックで0→16 ptに進んだ。上矢印の長押しで連続移動し、続く1クリックで16 pt戻った。ページ移動、Helpを閉じた後の入力ファイルの一致も確認した。[英語の矢印](../../local/juce-retirement-dec01/cursor-help-scroll-accepted.53f8af5f/signed-arrow-en/) · [日本語の矢印](../../local/juce-retirement-dec01/cursor-help-scroll-accepted.53f8af5f/signed-arrow-ja/)
