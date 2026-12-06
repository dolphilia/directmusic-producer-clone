# Helpの外枠からDocumentWindowを撤去

標準macOS Releaseでは `HelpWindow` の外枠を `Component` とし、既存の `AppKitWindow` に所有元、閉鎖、表示、タイトル、リサイズ範囲を渡す。アクティブ状態はAppKitのキーウィンドウ状態から取得する。本文の従来部品には埋め込みpeerを使い、比較構成では `DocumentWindow` から開く。[Helpの外枠](../../apps/desktop/src/appearance/HelpWindow.cpp:1170)

署名済み展開候補の実行ファイルSHA-256は `77fb9dff1cf3cd87db310dc434cb1c1e598150d6e1e5e57632a8b5ac21253d99`、ZIPは `cae843d5014b3b055944f953fda7a5e6f60986aa09008841bc9a9d6a67ab9ca1`。標準ReleaseのCTest 160件と比較構成159件が成功した。再リンクした実行コードは署名済み候補と一致した。`HelpWindow.cpp.o` の `DocumentWindow` コンストラクター参照は比較構成だけにあり、標準でJUCE `DesktopWindow` を直接参照するソース単位は10から9になった。製品リンクには `juce_graphics` 18、`juce_gui_basics` 5オブジェクトがある。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-help-component-signed.YLfAfO/)

英語2×で `Meter Study.pro` を開き、F1を押した。先行候補 `2274c509…` と窓は `(315,165)` の740×508 ptで一致した。右下で50×45 pt広げた後の790×553 ptと、初期のAXテキストも一致した。全窓の比較では1,503,680画素のうち48,912画素に差があり、最大チャンネル差は17だった。Command＋Wで閉じると主窓にキー操作が戻った。[先行と候補の矩形・AX](../../local/juce-retirement-dec01/appkit-help-component-proof.eKzuJSsy/)

英語2×と日本語1×で `Count Study.pro` のF1からSegmentの記事を開き、Containerへのリンク、索引のフィルター、検索の該当なしと本文からの一致、Return、文字拡大、戻る・進むを操作した。両言語でCommand＋PのAppKit印刷プレビューを開いてEscで取り消し、Command＋Wで文書に戻った。両試行で入力Project一式を保持した。[英語の操作](../../local/juce-retirement-dec01/appkit-help-component-proof.eKzuJSsy/en-reskia/edit/) · [日本語の操作](../../local/juce-retirement-dec01/appkit-help-component-proof.eKzuJSsy/ja-reskia/edit/)

日本語900 pt・1×でHelp窓の背景初回失敗から復旧し、740×480 pxの診断PNGを出力した。英語では同じEV2785で2×→1×→2×と変更し、記事のサーフェス失敗時に直前のフレームを保持した。2×に戻してリサイズと文書への復帰を確認し、診断PNGは1,480×960 pxだった。[初回失敗と復旧](../../local/juce-retirement-dec01/appkit-help-component-proof.eKzuJSsy/geometry-ja1/) · [倍率往復](../../local/juce-retirement-dec01/appkit-help-component-proof.eKzuJSsy/geometry-resize-window-en2/)

候補264ファイルと検証資料212ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-help-window-host-2026-12-04.tsv)
