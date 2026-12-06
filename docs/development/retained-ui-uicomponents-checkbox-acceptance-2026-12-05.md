# クラシック風チェックボックスの独立試作での受入

2026年12月5日、macOS 15.8.3（24H241、arm64）。ローカルの `libuicomponents` コミット `15f58e98ee7170921c1a8e5173f6294b6fa2f8ea` からインストール済みパッケージを作り、Producerの独立試作の **Test Settings → Enable Workspace Toolbar** に接続した。実装元の引継ぎではリモートへのプッシュ前のコミット。 [依頼0002](../issues/0002-libuicomponents-classic-checkbox.md)

## 照合した結果

- `uic_classic_paint_checkbox` に、製品と同じ `caption` フォントで測ったラベル幅と文字サイズを渡した。描画アダプターは `UIC_STROKE_POLYLINE` の全点を1本の折れ線としてReskiaの `Painter::stroke` へ渡し、各命令のクリップを適用する。通常ボタンも同じ描画アダプターを使用する。
- 現行製品の `paintPropertyCheck` と、チェック有無、押下、無効のチェック有無、フォーカス、日英ラベル、ラベルなし、狭幅、原点移動と部分クリップを含む10ケースを1×／2×で比較した。**全20条件でRGBA画素が一致**した。既存の通常ボタンの二窓試験も再実行した。 [比較した描画コード](../../apps/desktop/src/appearance/PropertyFrame.cpp#L201)
- AppKitの実ウィンドウに合成イベントを送り、外部からの設定値反映は通知0回、クリック・Space・アクセシビリティ操作では各1回であることを、設定値とアクセシビリティの値を突き合わせて確認した。枠外での解放、Esc、無効状態のクリックとアクセシビリティ操作は通知0回。試作の設定窓を閉じて開き直しても、同一プロセス内の設定値が反映された。

## 構成と試験

固定コミットは外部ディスクの `scratch/retained-ui-checkbox-2026-12-05.rJaJrg/` に `git archive` で展開した。アーカイブのSHA-256は `21e03a30ee9fade0ac69ef1af1269b8f7d35c4c39d37625ad264d7097bf9ef3a`。ビルドは同ディスクの `build/retained-ui-checkbox-2026-12-05.rJaJrg/` で行った。`PropertyFrame.cpp` のSHA-256は `cef779b7ba09263a742382fe5c94bb3737ae9d0f8116c86bea6214f758bebde6`。ClayとReskiaは通常ボタン受入時の組み合わせを使った。 [前回の依存と構成](retained-ui-uicomponents-classic-acceptance-2026-12-05.md#構成と再現)

前回の共用インストール先には旧版の `uicomponents/widgets.h` も残っていたため、当初は新旧ヘッダーが混在してコンパイルに失敗した。同じ `libwindowhost` ビルドを専用の `windowhost-install/` に再インストールし、固定版の `libuicomponents` とそれぞれのCMakeパッケージを指定して試験した。 [ビルドの再現手順](../../apps/retained-ui-prototype/README.md#別リポジトリのライブラリを接続する)

| ビルド先のサブディレクトリ | 構成 | CTest |
| --- | --- | --- |
| `libuicomponents` | 固定版Release | 8/8 |
| `uicomponents-consumer` | インストール済みパッケージのC／C++利用 | 3/3 |
| `libuicomponents-asan` | 固定版ASan／UBSan | 8/8 |
| `producer` | 外部パッケージ版Release | 3/3 |
| `producer-asan` | Producer試作と `libuicomponents` をASan／UBSanで計測 | 3/3 |
| `producer-baseline` | 従来構成Release | 2/2 |

ASanのリーク検出は無効。受入範囲はmacOS独立試作にある二値チェックボックス一個。製品設定への接続、プロセスをまたぐ設定の復元、VoiceOverの前面操作、他OSは後続の検証項目とする。
