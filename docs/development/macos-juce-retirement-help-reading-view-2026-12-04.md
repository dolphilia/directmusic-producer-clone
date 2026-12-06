# Help本文のAppKit表示と入力

Helpの段落・表・外部パネル内の記事リンクを、共用スクロール領域とAppKitのアクセシビリティへ接続した。見出しの組版、行間と折返しはReskiaを使う。履歴の本文位置、記事・アンカーへの移動、Escと印刷からの復帰を既存のHelpカタログに接続した。[本文](../../apps/desktop/src/appearance/NativeHelpArticle_mac.mm) · [共用スクロール](../../apps/desktop/src/appearance/ClassicVerticalScrollArea_mac.mm)

署名済みarm64展開候補のSHA-256は `f49e63cce4fbab42c7d7175a436949e6c842c83c7583da01ee8e1eb7d1428c64`、ZIPは `81dc7513e542069ab3f5ab2491d4f8bc0b50b268bb5ce7b4e642001b0cefdd57`。標準160件と比較159件のCTestが通過した。描画専用67オブジェクトのJUCEヘッダー参照は0件。標準リンクは `juce_graphics` 18入力、`juce_gui_basics` 5入力で、ビューポートの直接生成は15翻訳単位だった。[署名候補と監査](../../local/juce-retirement-dec01/appkit-help-reading-view-signed.HhbfnD/)

英語2×で表示したSegmentの本文698,880画素は先行と一致した。F1で文書の該当記事を開き、日英でリンク移動、索引・本文検索、履歴の戻る・進む、文字拡大、印刷パネルと文書への復帰を照合した。診断PNGは英語2×の1480×960 pxと日本語1×の740×480 px。英語ではリサイズと同じEV2785での2×→1×→2×で前フレームを保持し、日本語では親フォームの初回失敗から復旧した。[日英と画素・診断](../../local/juce-retirement-dec01/appkit-help-reading-view-proof.kYu4Iw/)

この候補の外枠とナビゲーションは埋め込みpeerを使う。本文の候補と証拠をCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-plugin-parameters-help-reading-2026-12-04.tsv)
