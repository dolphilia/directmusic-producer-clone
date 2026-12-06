# Settingsの窓とページ枠

標準のSettingsをAppKitが所有する独立窓へ接続した。既存の設定ページと入力を埋め込み、背景とページ枠は入力peerの背後にあるReskia面から表示する。閉じた時にはAppKitの窓位置を保存し、既存の設定から同じ位置を復元する。分類、ページのコントロールと設定保存には既存の操作処理を使う。[Settingsの窓・背景・枠](../../apps/desktop/src/appearance/ApplicationSettings.cpp)

先行は `3f95522c…`。展開候補の実行ファイルは `36d174d98382d8ab7bec5c632a124a174a8a6197946345f075f42ca8fa19d268`、ZIPは `400eb37b48b8ec6382cb9c5a01d018499b89ee253e85fa4c3a21c613d3d09c57`。標準160件と比較159件のCTestが通過した。[保管台帳](../../local/external-storage/juce-retirement-settings-frame-2026-12-03.tsv)

- 英語2×で `Command＋,` からSettingsを開き、4分類、窓の移動、Escapeとメイン窓への復帰を照合した。表示直後、移動後、別起動の窓座標が先行と一致した。Workspace Toolbarの有効・無効を切り替え、両候補で保存した設定値が別起動後の表示と一致した。
- 日本語1×で同じ操作を行い、背景面の初回障害から同じ起動で復旧することを確認した。試験後に2×へ戻した。専用の `--snapshot-settings` で1228×620 pxの診断PNGを採取した。Settingsのラベルと共用チェックボックスの旧描画は続く項目で追跡する。
