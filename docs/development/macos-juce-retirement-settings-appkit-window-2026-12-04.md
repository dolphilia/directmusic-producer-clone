# Settingsの本文と入力からJUCE peerを撤去

標準macOS版では、分類、4つの設定ページ、ショートカットの表、ウィンドウの入力とAXを独立したAppKit窓に置く。本文とコントロールの表示にReskiaを使い、設定ファイルのキー、コマンド名と割当の取得、設定反映は既存の処理へ渡す。Audio / MIDIから開くMIDI/Performance OptionsはSettingsを親とし、閉じるとそこへフォーカスを戻す。[AppKit窓の実装](../../apps/desktop/src/appearance/NativeSettingsWindow_mac.mm) · [設定とコマンドとの接続](../../apps/desktop/src/appearance/ApplicationSettings.cpp)

署名済みarm64実行ファイルのSHA-256は `f4c83f72a9a8b61f0829c9516136e9bac81f77d9df395a1e2476deb8f68494ed`、ZIPは `d55be80332981dd304a21f34fc8f5137be61372d86b21e07dd1b7710a9bb0c43`。標準160件と比較159件のCTestが通過した。標準の `Viewport` 直接生成は18から17翻訳単位に減った。描画専用63オブジェクトのJUCEヘッダー参照は0件で、リンクには `juce_graphics` 18件と `juce_gui_basics` 5件が残る。[候補・署名・監査](../../local/juce-retirement-dec01/appkit-settings-container-windows-signed.l0UoEC/)

`Meter Study.pro` で、英語2×のショートカット表を先行 `ad674a1c…` と照合した。行とセルのAX、上下キー、Endから末尾のPlay / Stop Secondary 9、Homeから先頭のNew Files、縦ホイール、横の左右端を確認した。縦ホイール後のPlay From Startは両候補ともy座標332 pt。表の行領域204,752画素と横バー25,976画素は、初期・選択・縦移動と横の左右端で一致した。横移動時の列見出しには最大RGB差9があった。列メニューのEscと2つのコマンドを確認し、日本語1×で初回障害から復旧した。専用の診断PNGは1,228×620 pxだった。[ショートカット表の画素・AX・復旧](../../local/juce-retirement-dec01/appkit-settings-window-final-proof.NibGCu/)

英語2×から表示言語を日本語へ、縦表示の初期再生方式をページ送りへ変更し、別プロセスで両設定を復元した。先行する同実装の候補 `4339b6e9…` では日英のSettingsを614×338 ptで開き、(378, 250)から(426, 270)へ移動した位置とWorkspace Toolbarの設定を別起動で保持した。日本語1×の本文サーフェスの初回障害から復旧し、診断PNGを採取した。音声設定の親を変更した `8aa8ee6f…` では、キーによる分類の移動、オーディオ設定からのEscape、SettingsのCommand＋Wとメイン窓へのフォーカス復帰を確認した。[言語と再生方式](../../local/juce-retirement-dec01/appkit-settings-profile-proof.8mA9vi/) · [位置と初回障害](../../local/juce-retirement-dec01/appkit-settings-window-preferences-proof.kDJr8R/) · [音声設定からの復帰](../../local/juce-retirement-dec01/appkit-settings-window-preferences-proof.318CSP/)

署名候補と検証資料をCT2000X8に保管し、ファイルのSHA-256と展開後の署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-settings-window-2026-12-04.tsv)
