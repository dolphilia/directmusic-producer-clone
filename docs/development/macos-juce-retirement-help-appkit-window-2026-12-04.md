# Helpの独立AppKit窓

Helpのウィンドウ、ナビゲーション、記事をAppKitへ直接配置した。目次の展開・選択と索引・検索の結果はAppKitのキー操作とアクセシビリティに接続する。組版と表示はReskia、検索と履歴は共用Helpカタログを使う。比較構成は従来のホストを使う。[ウィンドウ](../../apps/desktop/src/appearance/NativeHelpWindow_mac.mm) · [目次](../../apps/desktop/src/appearance/NativeHelpContents_mac.mm) · [索引・検索](../../apps/desktop/src/appearance/NativeHelpTopicList_mac.mm)

署名済みarm64展開実行ファイルのSHA-256は `764049b3a2757df941b9d3571547a978501b06086f3788025394132e9837d1ae`、ZIPは `b484aa8af8b6eea892b0c01d8c08c8e1b915e3a6199794c392bbcae6cb553095`。標準160件と比較159件のCTestが通過した。描画専用70オブジェクトのJUCEヘッダー参照は0件。標準のビューポート直接生成は15から14翻訳単位へ減り、静的リンク入力は `juce_graphics` が18、`juce_gui_basics` が5だった。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-help-window-signed.NlcHRl/)

英語2×と日本語1×でF1、目次・索引・検索、リンク、戻る・進む、印刷と文書へのフォーカス復帰を確認した。英語では目次をLeft・Home・End・PageDownで操作し、倍率往復とリサイズでの復旧を確認した。日本語では索引と検索のかな変換、検索結果からの記事移動、初回の描画失敗からの復旧を確認した。英語の先行候補との比較で、本文698,880画素は一致した。目次領域の322,920画素では18,714画素に差があり、チャンネル最大差は27だった。コンテンツ全域の1,420,800画素では31,893画素に差があり、最大差は28だった。[日英の操作・画素・診断](../../local/juce-retirement-dec01/appkit-help-window-proof.fnNFC5/)

候補265ファイルと検証資料378ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-help-window-2026-12-04.tsv)
