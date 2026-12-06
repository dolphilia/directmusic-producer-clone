# uicomponents::classic の独立試作での受入

2026年12月5日、macOS 15.8.3（24H241、arm64）。`libuicomponents` の固定コミット `6950e9faee8f210f0f359272cd866d4b765cad22` からCMakeパッケージをビルド・インストールし、Producerの独立試作の **Dock Tree** に接続した。 [依頼0001と受入条件](../issues/0001-libuicomponents-classic-button.md)

## 描画と操作

- **Dock Tree** の通常描画で `uic_classic_paint_button` を呼び出す。Reskiaの描画アダプターが `UIC_FILL_RECT` と `UIC_TEXT` を処理し、各命令のクリップを適用する。テキストは製品と同じ `caption` フォントで描画する。
- 通常・ホバー・押下・無効・フォーカスの5状態と、原点を移動し部分クリップしたフォーカス状態を、1×／2×で製品の `ClassicButtonPaint` と照合した。**計12条件ですべてのRGBA画素が一致**した。外枠とベベル、面色、点線フォーカス枠の代表点、押下時にラベルが右下へ1 pt動くことも従来の試験で確認した。 [比較基準](retained-ui-classic-button-2026-12-05.md)
- AppKitの実ウィンドウと合成イベントで、マウス・Space・アクセシビリティ操作によるドック復帰を確認した。既存の親子メニュー、描画失敗からの復旧、旧ウィンドウからの入力拒否の試験も通過した。

## 構成と再現

固定コミットを `git archive` で `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/retained-ui-uicomponents-classic-2026-12-05.EF1XER/` に展開した。アーカイブのSHA-256は `e4e1743a9f36b2c759858defa5531fb4aac171971fe41e9ce1fd70e1d0c603a5`。出力先は同じ外部ディスクの `build/retained-ui-uicomponents-classic-2026-12-05.EF1XER/`。`libwindowhost` のインストール済みパッケージ、Clay、Reskiaは前回の組み合わせを使用した。 [外部依存の先行記録](retained-ui-external-libraries-2026-12-05.md#使用したソースとビルド) · [ビルドの再現手順](../../apps/retained-ui-prototype/README.md#別リポジトリのライブラリを接続する)

| ビルド先のサブディレクトリ | 構成 | CTest |
| --- | --- | --- |
| `libuicomponents` | 固定コミットのRelease | 7/7 |
| `uicomponents-consumer` | インストール済みReleaseパッケージのC／C++利用 | 3/3 |
| `libuicomponents-asan` | 固定コミットのASan／UBSan | 7/7 |
| `producer` | 外部パッケージ版Release | 2/2 |
| `producer-asan` | Producer試作と `libuicomponents` をASan／UBSanで計測 | 2/2 |
| `producer-baseline` | 従来構成のRelease | 2/2 |

サニタイザー試験のリーク検出は無効。受入範囲はmacOS独立試作の通常ボタン一個。製品への導入、VoiceOverでの前面操作、異なる倍率の実モニター間、他OSは後続の検証項目とする。
