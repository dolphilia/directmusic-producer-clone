# 共用チェックボックス

標準の `ProducerCheckBox` が所有する文字、チェックとフォーカスを、共用のReskia描画に接続した。入力、値の変更、アクセシビリティは既存のトグルが扱う。フォーム全体がReskiaでチェックを描く画面では部品の面を表示しない。[実装](../../apps/desktop/src/appearance/ProducerLook.cpp)

先行は `de684b6c…`。署名展開候補の実行ファイルは `a57a1d6a68ee207924ea2f15f46520b0b5bbe9255fade35f41a13f2bcc63a1a3`、ZIPは `ecb06111980876640303ba558c6bf4f935b527e60215d17aade24dfb16a3dfcb`。標準160件と比較159件のCTestが通過した。候補一式と検証資料124ファイルのハッシュ、展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-checkbox-2026-12-03.tsv)

- 英語2×でSettingsのWorkspace Toolbarをクリックで切り替え、Tabでフォーカスを移してSpaceで往復した。AXの選択値と設定ファイルの値を照合し、別起動で同じ値を復元した。対応する旧 `Classic check boxes` 描画呼出しは先行のみで記録した。
- 日本語1×でも同じ操作を行い、初回のサーフェス作成失敗を注入した起動での復旧を確認した。試験後に2×へ戻した。Settings診断PNGのSHA-256は `936c381afa5a1949c28a8a8ff5e54a8c119f2c5df4d6b4b8606b89ec1530cad3`。共用部品が所有する混合状態の表示はSwitch Pointの統合試験に引き継ぐ。
