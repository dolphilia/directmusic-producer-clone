# 0010 製品の共用操作に保持型UIを使う

2026年12月6日。macOS版のProject Tree行メニュー、Settingsの列見出しメニューとコマンド一覧に、`uicomponents::core` の配置とクリップを使う。保持した行の矩形をReskia、ポインター判定、AppKitのアクセシビリティに渡す。パネルの表示、キーとmacOSメニュー間の切替はAppKitが担当し、文書コマンドは既存の製品モデルで実行する。 [接続と受入記録](../development/post-juce-retained-project-menu-2026-12-06.md)

Clayで列を配置し、製品既存のフォント計測と余白からパネル幅を決める。SettingsとFile Propertiesの代表チェックボックスに `uicomponents::classic` の描画を使い、クリック・キー・AXの操作を同じ状態更新に接続する。既存の設定、履歴、保存が値を所有する。 [実装境界](../architecture/macos-native-services-and-retained-ui.md)
