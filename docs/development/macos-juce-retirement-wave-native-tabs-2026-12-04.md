# Wave文書・項目・Trackのタブ

Waveの3入口のページとタブを共用のアプリ側コンポーネントへ接続した。文書の斜めのタブ、配置項目とTrackのタブ幅、重なり、狭幅のAppKit一覧を維持した。JUCEのタブ部品へReskia面を後から差し込む実装を標準から外し、旧タブのLookAndFeelは比較構成で使う。[共用タブ](../../apps/desktop/src/appearance/NativePropertyTabStrip.cpp) · [Waveのページ接続](../../apps/desktop/src/editors/WavePropertyControls.cpp)

署名済みarm64展開候補は `e485c750126a53a97c3db8f0d0bc36bc8fb19e84cd55db4278f3cbc244b98730`、ZIPは `ad7401422fe3c8e39a6ab6424028aaa710d572667f3329e882c6b6bcb34f7b0c`。標準160件と比較159件のCTestが通過した。製品側オブジェクトから `TabbedComponent`、`TabbedButtonBar`、`TabBarButton` への直接参照は標準で0件。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補](../../local/juce-retirement-dec01/appkit-wave-native-tabs-signed.8vgUDN/) · [タブ型の参照監査](../../local/juce-retirement-dec01/appkit-wave-native-tabs-signed.8vgUDN/linkage/) · [外付け保管台帳](../../local/external-storage/juce-retirement-wave-native-tabs-2026-12-04.tsv)

Wave文書の広幅・狭幅で、一覧のEsc、ReturnによるPerformanceの選択、マウスによるVariationsの選択と再拡幅を確認した。英語2×の7状態のAXは先行と一致し、一覧の再表示中を除く5状態の領域では1,478,640画素が一致した。一覧の再表示中の2状態では最大チャンネル差が6だった。日本語1×ではWave文書と配置項目の一覧の初回描画失敗から復旧した。[画素・AXと日英の実行結果](../../local/juce-retirement-dec01/appkit-wave-native-tabs-proof.yt3QHD/) · [比較値](../../local/juce-retirement-dec01/appkit-wave-native-tabs-proof.yt3QHD/comparison.txt)

日本語でWave項目を −6.15 dB、Wave TrackとWave Partをそれぞれ −26.34 dBに変更し、履歴と別起動を確認した。保存SGPは先行と全バイト一致した。SHA-256は `92467c6c4520de5d53d1e806adbfefad02da15039ec592824d4a3cb8d26d6794`。[履歴・保存・別起動](../../local/juce-retirement-dec01/appkit-wave-native-tabs-proof.yt3QHD/gains/verified-wave-direct/)
