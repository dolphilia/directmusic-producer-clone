# BookmarksのAppKit操作と浮動窓

2026-12-04。JUCE描画退役の段階6b。標準のBookmarksツールバーをAppKitの一覧と3個のボタンへ移し、ドックと独立した浮動窓で同じ操作部を共用した。浮動窓の埋め込みJUCE peerを外した。呼び出し可能かを選択時に確認し、演奏状態の復元に成功したとき表示中の項目を更新する。登録名の入力後は元のAdd Bookmarkボタンへフォーカスを戻す。[本文と入力](../../apps/desktop/src/appearance/NativeBookmarksToolbar_mac.mm) · [既存の登録・呼び出しとの接続](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `d3599877fcfecdcaa9e69954fadad1a072612599a25adaab9c27a4f16a8fe936` |
| アドホック署名済みZIP | `e41e9e9a1e1ef6ba8233da22e50bedc0c81b496de971ee52404ec16c9cf2ddd9` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準ReleaseのCTest全160件と比較構成の全159件が通過し、ZIPから展開したアプリの署名を確認した。リンク監査で描画専用80オブジェクトのJUCEヘッダー参照は0件、標準の製品オブジェクトからのJUCE Graphicsメソッド、Viewport、ScrollBarの直接参照は0翻訳単位だった。リンク入力に `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトを確認した。[候補、CTest、リンク監査](../../local/juce-retirement-dec01/appkit-native-bookmarks-menu-signed.jOVsfK/)

`Secondary Slots.pro` の作業コピーを英語2×、日本語1×で開いた。一覧のEsc、Prepared Cuesの呼び出し、浮動窓からの名前入力と取消し、Add Bookmarkへのフォーカス復帰を確認した。英語はClassic Bookmark、日本語は「浮動確認」を登録した。Secondaryを4枠から5枠へ増やして更新し、4枠へ戻して同じ項目を呼び出すと5枠へ復元した。別プロセスで浮動位置 (391, 814, 240, 55) ptを復元し、呼び出しで5枠とCue Aを確認した。

| 保存時点 | 英語2×のSHA-256 | 日本語1×のSHA-256 |
| --- | --- | --- |
| 追加 | `9c0723397cf99a149f53cc93998505648bb1c13a36c0dfe61ab91db2b7b756fd` | `63b54c6ef360bc47e51e80ad04011bf485f335840cffab564da2e3cead8f305c` |
| 更新 | `1059d53d8cc82b94a405b42c617724af720847bf40d1b53ab78e3abfda674a44` | `809d91a9b9aa3f3794a0ec02159a40e8e50168935d8cf8c9d42df32366946c0d` |
| 1件削除と全削除の取消し | `31fc9c309d2dad480c345c5cc869251b5daead8f545badb5cc27e7b55d8f05f7` | `31fc9c309d2dad480c345c5cc869251b5daead8f545badb5cc27e7b55d8f05f7` |

既存の独立RIFF読取で登録名、Primary／Secondary参照、枠数を検査した。英語の追加・更新は先行の保存結果と全バイト一致した。両言語とも全削除を確定すると一覧が無効になり、表題のダブルクリックで再ドックした。参照素材は入力と全バイト一致した。候補と証拠をCT2000X8へ転送し、ハッシュと展開したアプリの署名を確認した。[先行の登録・更新](macos-reskia-bookmark-transport-integration-2026-11-29.md#bookmarkの入力更新削除) · [日英の操作と独立読取](../../local/juce-retirement-dec01/appkit-native-bookmarks-complete-proof.3GLCpX/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-bookmarks-toolbar-2026-12-04.tsv)
