# Settingsのラベル

標準Settingsの各ラベルを専用Reskia面へ移した。分類の切替や有効状態が変わると、既存の文字列、色、文字サイズから描画を更新する。入力とアクセシビリティの役割は既存のラベルが持つ。[実装](../../apps/desktop/src/appearance/ApplicationSettings.cpp)

先行は `36d174d9…`。署名展開候補の実行ファイルは `de684b6cc63df879360e9da2627ea078419ce78ebae2bca7efab277c1c6a3c21`、ZIPは `b9366f2503b68690053da3db2ec575dd078019536980751edcbb303b1abb2770`。標準160件と比較159件のCTestが通過した。ZIPと展開アプリを含む253ファイル、操作記録110ファイルのSHA-256と展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-settings-labels-2026-12-03.tsv)

- 英語2×でGeneral、Experiments、Shortcuts、Audioの4分類を開いた。各窓の採取領域は1228×676 pxで一致し、分類別の画像差は順に9,685、10,562、8,189、9,218画素だった。窓枠を含む画面収録で集計した。Workspace Toolbarの切替値と、移動した窓の位置を別起動で復元した。
- 日本語1×で4分類、無効ラベル、初回のサーフェス作成失敗からの復旧と設定の別起動を確認した。試験後に2×へ戻した。専用診断PNGのSHA-256は `8f7b8169b0060d6e6ecfa6fcbfc41ebaa77588c22d36d8fc4b9d9f28f5223b68`。先行で通った `Settings page labels` の旧描画呼出しは同じ操作の候補では記録されなかった。
