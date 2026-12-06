# HelpのPDF印刷

`Count Study.pro` のF1からHelpを開き、索引で「パターンエディターとパート表示」を選んだ。記事の印刷からmacOSのPDF保存を使って出力した。本文、見出し、表と関連記事の表示、印刷後のHelpと主文書への復帰を照合した。素材の作業コピーは試験の前後で全ファイルのSHA-256が一致した。[印刷経路](../../apps/desktop/src/appearance/HelpPrint_mac.mm) · [保管台帳](../../local/external-storage/juce-retirement-help-print-2026-12-03.tsv)

英語2×では先行 `68c6bd88…` と署名展開候補 `ec296d4d…` の両方でA4・2ページを出力した。各ページを115 dpiでレンダリングしたPNGと抽出テキストがそれぞれ全バイト一致した。候補のPDFのSHA-256は `db557d31ee36e08db01872435c8904f7acf312e27334a614cf2167b01538b97c`。

日本語1×では同じ候補からA4・1ページを出力した。レンダリング画像とmacOSのPDFKit、pdfplumberで日本語の見出しと本文を確認した。pypdfでの抽出では日本語の文字が変わることも記録した。候補のPDFのSHA-256は `be35b2dd8fe9b0d1fff71e28f856495a56b4f8d208445e047f8a72ea32db14d3`。試験後に2×へ戻した。印刷先はmacOSのPDF保存を使用した。
