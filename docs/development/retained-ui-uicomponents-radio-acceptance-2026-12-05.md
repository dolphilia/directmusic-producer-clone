# クラシック風ラジオグループの独立試作での受入

2026年12月5日、macOS 15.8.3（24H241、arm64）。ローカルの `libuicomponents` コミット `879210d7ca1afee7ed56f204c4bf31a8fdd02868` からインストール済みパッケージを作り、Producerの独立試作の **Test Metronome → Record Only／All Playback** に接続した。実装元の引継ぎではリモートへのプッシュ前のコミット。 [依頼0003](../issues/0003-libuicomponents-classic-radio-group.md)

## 照合した結果

- 外円・内円・選択点の `UIC_FILL_ELLIPSE` をReskiaの `Painter::ellipse` に接続した。ラベルは製品と同じ `caption` フォントで計測・描画し、その幅を `uic_classic_paint_radio` に渡した。描画命令ごとにクリップを反映する。
- 選択と非選択、押下、無効の選択有無、フォーカス、日英ラベル、ラベルなし、狭幅と部分クリップを含む10ケースを1×／2×で比較し、**全20条件で製品の `paintPropertyRadioButton` とRGBA画素が一致**した。通常ボタンとチェックボックスの画素・操作試験も再実行した。 [製品の描画基準](../../apps/desktop/src/appearance/PropertyFrame.cpp#L257)
- AppKitの実ウィンドウと合成イベントで、クリック・矢印キー・アクセシビリティ操作で選択が排他的に切り替わり、変更ごとに通知が1回であることを確認した。外部からの値反映、選択済み項目の再実行、無効項目の操作では通知0回。矢印キーの折り返しと無効項目のスキップ、アクセシビリティが公開する選択・フォーカス・有効状態も照合した。
- **Record Only** を確定済みの状態で **All Playback** へ変更し、Escで閉じてから再び開くと **Record Only** が選択された。**All Playback** に変更してOKで閉じた後の開き直しでは **All Playback** が選択された。確定済み設定は試作プロセス内で保持する。 [製品の比較記録](macos-juce-retirement-palette-radio-2026-12-03.md)

## 構成と試験

固定コミットは外部ディスクの `scratch/retained-ui-radio-2026-12-05.9tigwh/` に `git archive` で展開した。アーカイブのSHA-256は `1d6f538e49113c4d61d8905b50f96e75450aa6f6ff644fe331f1ebb0d182499d`。ビルドは同ディスクの `build/retained-ui-radio-2026-12-05.9tigwh/` で行った。チェックボックス受入時の `libwindowhost` 専用パッケージ、Clay、Reskiaを使用した。 [前回の構成](retained-ui-uicomponents-checkbox-acceptance-2026-12-05.md#構成と試験) · [ビルド手順](../../apps/retained-ui-prototype/README.md#別リポジトリのライブラリを接続する)

| ビルド先のサブディレクトリ | 構成 | CTest |
| --- | --- | --- |
| `libuicomponents` | 固定版Release | 9/9 |
| `uicomponents-consumer` | インストール済みパッケージの外部利用 | 3/3 |
| `libuicomponents-asan` | 固定版ASan／UBSan | 9/9 |
| `producer` | 外部パッケージ版Release | 4/4 |
| `producer-asan` | Producer試作と `libuicomponents` をASan／UBSanで計測 | 4/4 |
| `producer-baseline` | 従来構成Release | 2/2 |

ASanのリーク検出は無効。受入範囲はmacOS独立試作の二択フォーム。製品メトロノームへの接続、実行プロセスをまたぐ保存・復元、前面でのVoiceOver操作、他OSは後続の検証項目とする。
