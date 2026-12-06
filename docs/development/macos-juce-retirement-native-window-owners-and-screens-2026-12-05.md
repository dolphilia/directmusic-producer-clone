# 設定とイベント窓の親、および浮動窓の画面範囲をAppKitへ移行

2026-12-05、段階6b。Settings、Script Routine、Segment Trigger、Transition OptionsにAppKit主窓のコンテンツビューを渡す。主窓の配置復元と浮動窓の移動・寸法はAppKitの画面と作業領域を使う。ウィンドウを含む画面は重なり面積、ドラッグ開始点は点を含む画面から選ぶ。ドックしたProject Treeの描画と入力はAppKitのビューを使い、MainのJUCE子コンポーネント登録を外した。[主窓とウィンドウの入口](../../apps/desktop/src/Main.cpp) · [画面範囲](../../apps/desktop/src/appearance/NativeAppKitWindow_mac.mm) · [浮動窓](../../apps/desktop/src/appearance/FloatingStatusWindow.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `f8589a3df8169dcb4d7fc4dd2cb47deaf0bfa4d1368f07c2d027434f84ee75f1` |
| 署名済みZIP | `0bf836bcf76ea55b896f113294922771f834fd61fae974170dbb89cf14c165b9` |

日本語1×で主窓をリサイズし、全画面・最小化からの復元と別起動の寸法を確認した。英語2×で共有方式のStandardと独立方式のTransportの浮動・Esc・再ドックと別起動、および独立方式でProject Treeのドラッグ像と浮動を照合した。Settingsは独立方式の英語2×で音声設定とキーによる復帰、共有方式の日本語1×で初回描画障害からの復旧と設定の別起動を確認した。[日英の主窓と浮動窓](../../local/juce-retirement-dec01/appkit-native-window-owner-screens-proof.YDG3iB/)

共有方式のScript Routine、独立方式のSegment Triggerで時刻入力のEsc・OK・Undo／Redoを照合した。標準ReleaseのCTest 160件、比較構成の159件が通過した。物理ディスプレイ間の移動は統合試験に引き継ぐ。[Script Routine](../../local/juce-retirement-dec01/appkit-native-window-owner-screens-proof.YDG3iB/script-shared-en2/) · [Segment Trigger](../../local/juce-retirement-dec01/appkit-native-window-owner-screens-proof.YDG3iB/trigger-independent-en2/) · [候補とCTest](../../local/juce-retirement-dec01/appkit-native-window-owner-screens-signed.TL2sNl/)

独立方式のTransportで指定した切替から、Host → Bridge → Secondの順と自然終了を確認した。48 kHzの外部callback欠落、期限超過、ルーティング欠落は各0件で、自然終了後の最終ブロックのピークは0だった。同じ候補でSequenceのピッチ用スクロールバーの上下ボタン・つまみとMuteの上下操作を再確認した。[Transitionの実機記録](../../local/juce-retirement-dec01/appkit-native-window-owner-screens-proof.YDG3iB/transport-independent-en2/) · [SequenceとMute](../../local/juce-retirement-dec01/appkit-native-window-owner-screens-proof.YDG3iB/rails-independent-en2/)

再リンクの実行コードは展開候補と一致した。描画専用140オブジェクトのJUCEヘッダー参照と、製品73オブジェクトの描画APIへの直接参照は各0件だった。候補267件と検証資料351件のSHA-256、展開バンドルの署名を保管先で照合した。[リンク監査](../../local/juce-retirement-dec01/appkit-native-window-owner-screens-signed.TL2sNl/linkage/) · [保管台帳](../../local/external-storage/juce-retirement-native-window-owners-and-screens-2026-12-05.tsv)
