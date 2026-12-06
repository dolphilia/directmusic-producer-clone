# 旧JUCE窓の描画入口を比較構成へ移動

JUCEの文書窓フラグを使っていた標準のタイトルボタン生成を、製品の最小化・最大化・閉じる操作を直接受け取る共通処理へ移した。文書窓のボタン生成・配置と、タイトルおよびリサイズ枠の描画を含む5つの旧 `LookAndFeel` メソッドは比較構成に残した。コンパイル後の標準 `ProducerLook` には各定義が0件、比較構成には各1件だった。[ソース](../../apps/desktop/src/appearance/ProducerLook.cpp) · [リンク監査](../../local/juce-retirement-dec01/appkit-legacy-window-faces-signed.BkwvOl/linkage/)

署名済み候補のarm64実行ファイルは `01d7f72aa30e89e49596fa47dfeeebac6303c451d373989636b5ffdc82eba0a4`、ZIPは `0ed964aa623330a23aacf6b732038b833b20d453aad16354b5cd5c3ca401cee6`。標準Releaseは160件、比較構成は159件のCTestが通過した。標準は `juce_graphics` 18、`juce_gui_basics` 5オブジェクトを静的にリンクする。[候補とCTest](../../local/juce-retirement-dec01/appkit-legacy-window-faces-signed.BkwvOl/)

英語1280 pt・2×の共有・独立ビューで子文書を動かし、枠のリサイズ、タイトルのダブルクリック、ボタンのホバー・押下、最小化・復元、閉じる操作、Cmd+WとClose Allを確認した。日本語900 pt・1×の独立ビューで診断PNG、倍率変更中の描画障害からの復旧を確認した。英語2×の全窓比較6組では、各4,239,360画素のうち12,269〜12,730画素が変わり、最大チャンネル差は218だった。[画面・AXの記録](../../local/juce-retirement-dec01/appkit-legacy-window-faces-proof.1pGnbS/)

候補265件と検証資料220件をCT2000X8へ保管し、全件のハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-legacy-window-faces-2026-12-04.tsv)
