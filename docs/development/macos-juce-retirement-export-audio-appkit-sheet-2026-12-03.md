# Export AudioのAppKitシート

Export Audioの範囲入力を共用の `AppKitContentSheet` に移した。AppKitが親窓とシートの入力およびAXを持つ。既存のReskia本文をシートの `NSView` に直接接続し、範囲を確定してシートが閉じた後に保存先を開く。Bookmarkも同じウィンドウ制御を使う。[共用シート](../../apps/desktop/src/appearance/AppKitContentSheet_mac.mm) · [フォームと保存先の接続](../../apps/desktop/src/Main.cpp)

署名済みarm64展開実行ファイルのSHA-256は `a34db663060fc453b82cf6ae5009d6229569e8556993bb29d785b46c9a1c0edd`、ZIPは `c3c0ae10619c07c44704891442da1464a91b7d41730439e8c9c191e07273bf19`。標準160件と比較159件のCTestが通過し、外部保管先のパッケージと実行資料の一致および展開アプリの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-export-audio-appkit-sheet-2026-12-03.tsv)

英語2×で開始、終了、レート、Choose、CancelのTab順、Esc、負値・非整数の警告、診断PNG、共用化後のBookmarkの取消しを確認した。日本語1×で初回サーフェス生成失敗からの復旧を確認した。英語2×と日本語1×で768〜5376 tickを44.1 kHzステレオに書き出し、両回とも独立のオフライン出力と先行候補のWAVに全バイト一致した。SHA-256は `f0b2d337516ae1acb58cec5771958146e5a482e2b2f50dcd0ace090690d19c8b`。各試験の素材は一致した。音声の確認範囲はオフラインWAVの照合。[先行の範囲出力](../../local/juce-retirement-dec01/export-range-reference-valid-en2/) · [範囲と診断](../../local/juce-retirement-dec01/appkit-export-audio-sheet-proof.sRMGJe/)
