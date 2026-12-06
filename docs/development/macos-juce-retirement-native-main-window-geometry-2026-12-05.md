# 主窓の座標と補助窓の親をAppKitから取得

2026-12-05、段階6b。ドックの画面座標をAppKitの配置基準で変換し、作業領域の提示状態をAppKit窓とビューから取得する。PropertiesとWave項目の浮動窓は主窓のコンテンツビューに関連付ける。Help、DLS操作の警告、アプリの通知の配置にはAppKitの画面作業領域を使う。比較構成はJUCEのウィンドウ座標を使う。[主窓](../../apps/desktop/src/Main.cpp) · [AppKitの座標取得](../../apps/desktop/src/appearance/NativeAppKitWindow.h) · [作業領域](../../apps/desktop/src/appearance/Workspace.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `54013fcd7a6583b9cf9a8084a0d704193dcef46a4ff57d70ea04ba7db7efe601` |
| 署名済みZIP | `2f95ad0cbdc46a0b49f0dfbeec5c24deb7c7ab06640c1eece4a826d70fa769d7` |

英語2×でStandardと独立方式のTransportの取り外し・Esc・再ドックを確認した。日本語900 pt・1×で描画失敗後のドックを照合した。英語2×のHelp、Script Routineの浮動Propertiesの移動・リサイズ・閉鎖・Esc・別起動後の寸法を確認した。Wave項目では4タブを開き、別プロセスで同じ項目を再表示した。[操作・画面・AX](../../local/juce-retirement-dec01/appkit-native-main-window-geometry-proof.01lyNc/)

標準ReleaseのCTest全160件と比較構成の全159件が通過した。描画専用140オブジェクトでJUCEヘッダー参照が0件、アプリ側73オブジェクトで描画・組版・画像への直接参照が0件だった。リンクには `juce_graphics` の18入力と `juce_gui_basics` の5入力が残る。[署名済み候補と監査](../../local/juce-retirement-dec01/appkit-native-main-window-geometry-signed.MylPb3/)

候補267件と検証資料251件のSHA-256と、展開済みバンドルの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-native-main-window-geometry-2026-12-05.tsv)
