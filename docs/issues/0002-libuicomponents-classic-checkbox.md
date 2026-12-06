# 0002 クラシック風のチェックボックスを追加する

| 項目 | 内容 |
| --- | --- |
| 作業先 | `libuicomponents` |
| 状態 | **受入済み（macOS独立試作）** |
| 前提 | [依頼0001の通常ボタンを受入済み](0001-libuicomponents-classic-button.md) |
| Producer側の接続先 | `apps/retained-ui-prototype` の **Test Settings → Enable Workspace Toolbar** |
| 製品側の比較対象 | Settings の **Enable Workspace Toolbar** |

## 実装プロンプト

`libuicomponents` リポジトリで、`uicomponents::classic` に通常の二値チェックボックスの描画を追加してください。通常ボタンを受け入れたコミットは `6950e9faee8f210f0f359272cd866d4b765cad22` です。現在の作業ツリーを確認し、既存のC17ライブラリとインストール済みCMakeパッケージに追加してください。三状態、ラジオ、Producerへの接続は後続の作業です。

### 実装範囲

- `<uicomponents/classic.h>` に、`uic_widget_info` で取得した `UIC_CHECKBOX` の `UicWidgetInfo` と `UicPainter` を受け取る描画入口を追加してください。関数名の候補は `uic_classic_paint_checkbox` です。描画は `checked`、`entry.enabled`、`entry.pressed`、`entry.focused` を読み取り、部品の値更新・入力・アクション通知は既存のチェックボックスを使ってください。
- 基準はProducerリポジトリの `apps/desktop/src/appearance/PropertyFrame.cpp` にある `paintPropertyCheck` の通常二値経路です。利用できる場合は `../directmusic-producer-clone/` から参照してください。Settingsでの呼び出しは同リポジトリの `apps/desktop/src/appearance/NativeSettingsWindow_mac.mm` にあります。
- 指標は左から4 pt、縦中央に配置した12×12 ptの四角です。上・左の縁は有効時 `0xff666666`、無効時 `0xffa0a0a0`、右・下は `0xffb5b5b5`。面は有効かつ押下していないとき白、押下時と無効時は `0xffd4d0c8`。チェック印は指標左上から `(3, 5.5) → (5, 8.5) → (9, 3.5)`、線幅1.5 ptで、有効時は黒、無効時は `0xff777777` とします。既存の命令で描ける構成を優先し、線の継ぎ目の再現に描画命令の変更が必要な場合は、利用側に必要な変更とともに示してください。
- ラベルは左端から19 ptの位置に左揃えで描き、Producer側のアダプターで既存の `caption` 書体を選びます。英語の比較条件は11 ptです。ラベル付きの点線フォーカス枠は、ホストが同じ書体・サイズで測ったラベル幅を使い、部品の右端に収めてください。ラベルなしでは指標の周囲に描きます。文字サイズ・計測幅を受け渡す公開APIは、小さな呼び出し例とともに示してください。
- 座標と寸法は論理ポイントを使い、指標・チェック印・ラベル・フォーカス枠の描画命令に部品のクリップを反映してください。狭い枠ではラベル領域の幅を安全に扱ってください。

### ライブラリ側の完了条件

1. 記録用描画先で、チェックの有無、押下、無効、フォーカス、部分クリップを確認してください。非ゼロ原点、狭い枠、日英ラベルとラベルなしも比較し、フォーカス枠の右端が計測値と部品幅に従うことを確認してください。
2. 既存の通常ボタンとチェックボックスのCTestを実行し、外部からの `uic_checkbox_set` が通知なしで値を反映し、クリック・Space・`uic_activate` による変更が一度だけ通知されることを照合してください。
3. `find_package(uicomponents CONFIG REQUIRED)` でインストール済みの `uicomponents::classic` をリンクし、新しい描画APIを呼ぶ外部プロジェクトの試験を追加または拡張してください。
4. 返却時に、Producer側で固定するコミット、公開ヘッダーと関数、最小の呼び出し例、描画命令や書体計測に関するアダプター側の変更、CTestの結果と未確認事項を記載してください。

## Producer側の受入条件

1. 現行の `paintPropertyCheck` を基準に、設定値を持つ独立試作のチェックボックス一個で、指標・チェック印・ラベル・フォーカス枠・クリップを1×／2×で照合する。通常ボタンの画素・操作試験も再実行する。 [現行の描画](../../apps/desktop/src/appearance/PropertyFrame.cpp#L201) · [Settingsでの使用箇所](../../apps/desktop/src/appearance/NativeSettingsWindow_mac.mm)
2. アプリから設定値を反映したときの通知回数が0回、クリック・Space・アクセシビリティで値を変えたときの通知と設定反映が各1回であることを確認する。無効時と押下取消しも同じフォームで照合する。
3. 受領したコミット、公開APIと試験結果、Producerでの照合結果を本書へ追記する。製品への導入では Settings の **Enable Workspace Toolbar** を候補とし、設定の別起動復元を別途確認する。 [Settingsの既存検証](../development/macos-juce-retirement-checkbox-2026-12-03.md) · [汎用UI部品の導入計画](../plans/macos-ui-components-library-plan.md)

## 実装結果とProducer側の受入

- 実装元からローカルの固定コミット `15f58e98ee7170921c1a8e5173f6294b6fa2f8ea` を受領した。公開APIは `uic_classic_paint_checkbox(info, font_size, label_width, painter)`、CMakeターゲットは `uicomponents::classic`。新しい `UIC_STROKE_POLYLINE` をProducerの描画アダプターへ接続した。
- 2026年12月5日、固定版をmacOS独立試作で受け入れた。1×／2×の全20条件で現行製品の描画とRGBA画素が一致。設定値の外部反映で通知0回、マウス・Space・アクセシビリティ操作で各1回、無効時と押下取消しは0回を確認した。
- 固定版のRelease・ASan／UBSanは各8/8、インストール済みパッケージ利用は3/3。Producer外部パッケージ版のRelease・ASan／UBSanは各3/3、従来構成Releaseは2/2。 [受入記録](../development/retained-ui-uicomponents-checkbox-acceptance-2026-12-05.md)
