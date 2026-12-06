# 浮動ツールバーとProject Treeの窓をAppKitに一本化

2026-12-05、段階6b。標準構成の浮動ツールバー11本とProject Treeは、AppKit主窓のコンテンツビューを親に指定して開く。標準の浮動窓クラスからJUCEの `Component` と、本文を持たない浮動窓を埋め込みpeerで開く予備経路を外した。タイトル操作から実行する非同期の再ドックは、浮動窓がまだ存在する場合だけ適用する。JUCEの文書窓は比較構成で使う。[浮動窓](../../apps/desktop/src/appearance/FloatingStatusWindow.cpp) · [ツールバーとProject Treeの配置](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `eddd16d2cf6b45e5f49844e8822633c654cf6e68e136ece3e20dd6a8fa703266` |
| 署名済みZIP | `e77362553782d1e1cd51f63c960614d0986f3d0aba72389b085bd5547aee5f3a` |

英語2×の共有方式でStandard、日本語1×の初回描画失敗後にStandard、英語2×の独立方式でTransportのEsc・浮動・再ドックと別起動を照合した。Project Treeの浮動中の行・開閉・スクロールを日英で確認した。英語2×ではドックした全11本の操作部のAX座標が先行候補と一致した。標準160件・比較159件のCTestが通過した。[実画面とAX](../../local/juce-retirement-dec01/appkit-native-floating-palette-owner-proof.hKHghI/) · [署名済み候補とCTest](../../local/juce-retirement-dec01/appkit-native-floating-palette-owner-signed.RkItQZ/)

候補253件と検証資料225件のSHA-256と、展開済みバンドルの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-native-floating-palette-owner-2026-12-05.tsv)
