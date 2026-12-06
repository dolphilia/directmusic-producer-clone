# 0003 クラシック風のラジオボタングループを追加する

| 項目 | 内容 |
| --- | --- |
| 作業先 | `libuicomponents` |
| 状態 | **受入済み（macOS独立試作）** |
| 前提 | [依頼0002の二値チェックボックスを受入済み](0002-libuicomponents-classic-checkbox.md) |
| Producer側の接続先 | `apps/retained-ui-prototype` の **Test Metronome → Record Only／All Playback** |
| 製品側の比較対象 | メトロノーム設定の **Record Only／All Playback** |

## 実装プロンプト

`libuicomponents` の依頼0003として、`uicomponents::classic` にクラシック風のラジオ選択肢の描画を追加してください。Producerでは **Record Only／All Playback** の二択フォームで受け入れます。チェックボックスを受け入れたコミットは `15f58e98ee7170921c1a8e5173f6294b6fa2f8ea` です。現在の作業ツリーを確認し、既存のC17ターゲットとインストール済みCMakeパッケージへ追加してください。

### 実装範囲

- グループと選択肢の作成には既存の `uic_radio_group`／`uic_radio_option` を使います。排他選択、フォーカス、矢印キー移動、選択通知は既存の部品に任せます。画面上の選択肢の配置、設定の確定・取消しと永続化は利用側が担当します。
- `<uicomponents/classic.h>` に、`uic_widget_info` から得た `UIC_RADIO` の `UicWidgetInfo`、ラベルの文字サイズと計測幅、`UicPainter` を受け取る描画入口を追加してください。関数名の候補は `uic_classic_paint_radio` です。`checked`、`entry.enabled`、`entry.pressed`、`entry.focused` から選択肢を描画します。
- 外観はProducerの `apps/desktop/src/appearance/PropertyFrame.cpp` にある **`paintPropertyRadioButton` と `paintPropertyRadioIndicator`** を基準にしてください。利用できる場合は `../directmusic-producer-clone/` から参照してください。メトロノーム設定での呼び出しは同じリポジトリの `apps/desktop/src/appearance/MetronomeOptionsWindow_mac.mm` にあります。
- 指標は左から2 pt、縦中央の11×11 ptの円です。外円は有効時 `0xff707070`、無効時 `0xffa0a0a0`。内円は1 pt内側の9×9 ptで、有効かつ押下していないときは白、それ以外は `0xfff0f0f0`。選択点は外円の左上から各3.5 ptの位置に置く4×4 ptの円で、有効時は黒、無効時は `0xff808080` とします。円の描画は既存の `UIC_FILL_ELLIPSE` を使ってください。
- ラベルは左端から16 ptの位置に左揃えで配置し、有効時は黒、無効時は `0xff808080` とします。Producer側では11 ptの `caption` フォントを使用します。フォーカス枠は同じ書体・サイズで測ったラベル幅を切り上げ、ラベル領域の幅に収めたうえで、`paintPropertyRadioButton` と同じ位置へ点線を描いてください。ラベル幅が0のときは基準の挙動に合わせてフォーカスの点線を省きます。
- すべての座標と寸法は論理ポイントで表し、描画命令ごとに部品のクリップを渡してください。狭い枠でラベル領域が空になる場合と、空のクリップを扱ってください。

### ライブラリ側の完了条件

1. 記録用の `UicPainter` で、選択・非選択・押下・無効・フォーカスについて、円の順序と座標、色、ラベル、点線、クリップを照合する。非ゼロ原点、日英ラベル、ラベルなし、狭幅、部分クリップも試す。
2. 既存のラジオ試験で、クリック・矢印キー・`uic_activate` で新しい選択肢が選ばれたときに `UIC_RADIO_CHANGED` が1回発生し、選択済み項目の再実行と `uic_radio_select` による外部反映は0回と確認する。矢印キーの折り返しと、無効項目を飛ばすことも照合する。通常ボタンとチェックボックスの回帰試験も実行する。
3. インストール済みパッケージを `find_package(uicomponents CONFIG REQUIRED)` で読み込み、`uicomponents::classic` にリンクする外部プロジェクトから新しいAPIを呼ぶ。返却時に、固定するコミット、公開API、最小利用例、描画アダプターが扱う命令、試験結果、未確認項目を記録する。

## Producer側の受入条件

1. 固定版を独立試作の **Record Only／All Playback** に接続し、1×／2×で、丸枠・選択点・ラベル・フォーカス枠・クリップを製品の描画基準と照合する。 [描画基準](../../apps/desktop/src/appearance/PropertyFrame.cpp#L257) · [メトロノーム設定での使用箇所](../../apps/desktop/src/appearance/MetronomeOptionsWindow_mac.mm#L314)
2. クリック・左右キー・アクセシビリティ操作で、選択が排他的に切り替わることを確認する。外部からの値反映、再選択、無効項目、設定フォームの取消しについて、選択状態と通知回数を照合する。設定フォームでは編集中の選択と確定済みの設定を区別し、Escによる取消しで確定済みの値が変わらないことを確認する。 [現行製品の比較記録](../development/macos-juce-retirement-palette-radio-2026-12-03.md)
3. 通常ボタンとチェックボックスの回帰試験を再実行し、受け取ったコミットと実際の照合結果を依頼書に追記する。

## 実装結果とProducer側の受入

- 実装元からローカルの固定コミット `879210d7ca1afee7ed56f204c4bf31a8fdd02868` を受領した。公開APIは `uic_classic_paint_radio(info, font_size, label_width, painter)`、CMakeターゲットは `uicomponents::classic`。Producerの描画アダプターに `UIC_FILL_ELLIPSE` を接続した。
- 2026年12月5日、macOS独立試作で受け入れた。1×／2×の全20条件で製品の基準とRGBA画素が一致。マウス・矢印キー・アクセシビリティの排他選択と通知、Escによる取消しとOKによる確定を確認した。
- 固定版のRelease・ASan／UBSanは各9/9、パッケージの外部利用は3/3。Producer外部パッケージ版のRelease・ASan／UBSanは各4/4、従来構成Releaseは2/2。 [受入記録](../development/retained-ui-uicomponents-radio-acceptance-2026-12-05.md)
