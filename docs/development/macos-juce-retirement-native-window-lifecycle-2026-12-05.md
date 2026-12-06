# 主窓と浮動Propertiesの所有をAppKitへ移す

2026-12-05、段階6b。標準版は主窓と浮動Propertiesの `NativeAppKitWindow` を直接所有する。表示、整列、閉鎖、フォーカスと既存設定からの位置・全画面復元をAppKit窓へ接続した。共有表示で使うエディター入力用の埋め込みpeerは窓の所有クラスから分離した。従来の `AppKitWindow` コンポーネント所有クラスは比較構成で使う。[主窓とProperties](../../apps/desktop/src/Main.cpp) · [共有入力の接続](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `6d95a0f6ead283c2e19753dbca1c4f2a0be88e06137e3264938532a29b45f616` |
| 署名済みZIP | `7d273002a9a66640bfcd1c73c4151707f68910ba84afb4fbd23cea7648e735f1` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `d8f046dc72b7a47fd6d1d017e30ab9c3914424edd6ac9de83c4704e65b9d7b92` |

英語2×の共有・独立方式で2文書の移動・リサイズ・最小化・復元、Control＋TabとCommand＋E、キャプションとCommand＋Wでの閉鎖、SequenceとMuteの上下ボタンとつまみを照合した。両方式で48 kHz再生中にズームし、外部callback欠落、期限超過、ルーティング欠落と停止後ピークは各0だった。日本語1×で主窓の全画面・最小化・別起動時の寸法、Wave項目で時刻の取消しと適用を確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。[操作と画面](../../local/juce-retirement-dec01/appkit-native-window-lifecycle-proof.1kezLv/) · [候補とCTest](../../local/juce-retirement-dec01/appkit-native-window-lifecycle-signed.PwTMw0/)

Script Routine Propertiesを移動し、391×248 ptから444×285 ptへ拡大した。背景のリサイズ失敗を強制し、同一画面の1×／2×を往復して再描画と診断PNGを確認した。閉鎖で主窓へフォーカスが戻り、開き直してEscで編集中の値を取り消した。再表示と別起動の双方で `[665, 422, 444, 285]` に復元され、入力SGPは全バイト一致した。[Propertiesの位置と復元](../../local/juce-retirement-dec01/appkit-native-window-lifecycle-proof.1kezLv/properties-en2-verified/geometry.json)

描画ライブラリ140オブジェクトのJUCEヘッダー依存と、製品側73オブジェクトの監査対象への直接参照は0件。既存エディターと編集入力には `juce_graphics` 18、`juce_gui_basics` 5オブジェクトを引き継ぐ。候補267ファイルと操作記録414ファイルのSHA-256、展開アプリの署名を照合し、CT2000X8へ保管した。[リンク監査](../../local/juce-retirement-dec01/appkit-native-window-lifecycle-signed.PwTMw0/linkage/) · [アーカイブ台帳](../../local/external-storage/juce-retirement-native-window-lifecycle-2026-12-05.tsv)
