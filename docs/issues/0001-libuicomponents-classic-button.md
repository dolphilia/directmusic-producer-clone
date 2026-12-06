# 0001 クラシック風の通常ボタンを追加する

| 項目 | 内容 |
| --- | --- |
| 作業先 | `libuicomponents` |
| 状態 | **受入済み（macOS独立試作）** |
| Producer側の接続先 | `apps/retained-ui-prototype` の **Dock Tree** |
| 経緯 | 依頼文を保存する時点で、作業先のローカルリポジトリに実装コミットが揃っていたため、Producer受入待ちとして登録した |

## 実装依頼

### 目的

`libuicomponents` に、Windowsクラシック風の外観を複数のアプリで再利用するための `uicomponents::classic` ターゲットを追加してください。最初はテキスト付きの通常ボタン一種類を対象にします。Producerでは、独立試作の **Dock Tree** ボタンで現行製品の描画と比較します。

### 実装範囲

- C17の独立ターゲットを追加し、依存方向を `classic → widgets → core` としてください。クラシック側は既存の表示状態から描画命令を生成し、入力・フォーカス・アクション通知は既存の部品が、描画命令の実行と実フォントの解決は利用側が担当します。
- 公開ヘッダーは `<uicomponents/classic.h>` を候補とします。既存の `UicWidgetInfo` と `UicPainter` を受け取る小さな描画APIから始めてください。関数名の候補は `uic_classic_paint_button` です。インストール済みパッケージを `find_package(uicomponents CONFIG REQUIRED)` で読み込み、`uicomponents::classic` をリンクできるようにしてください。
- 通常・ホバー・押下の面はそれぞれ `0xffededed`、`0xfff5f5f5`、`0xffdadada` とします。上と左、下と右に1 ptの明暗ベベルを描き、押下時に明暗を反転します。
- ラベルは中央揃えとし、押下時に右下へそれぞれ1 ptずらします。有効時は黒、無効時は灰色を使い、フォーカス時は点線の枠を描きます。描画命令には部品のクリップを反映し、座標と寸法は論理ポイントで渡してください。
- 利用できる場合は、Producerのチェックアウト `../directmusic-producer-clone/apps/desktop/src/appearance/ClassicButtonPaint.cpp` の `paintClassicButtonFace` と `paintClassicButton` を参照してください。比較記録は同じチェックアウトの `docs/development/retained-ui-classic-button-2026-12-05.md` にあります。

### ライブラリ側の完了条件

1. 記録用の `UicPainter` で、通常・ホバー・押下・無効・フォーカスの描画命令、塗り順、ラベルの座標、クリップをCTestで確認してください。
2. 既存のCTestも実行し、インストール済みパッケージを別の最小CMakeプロジェクトから読み込んで、ヘッダーの利用、リンク、ボタン描画命令の取得まで確認してください。
3. Producerへの引継ぎとして、対象コミット、公開API、CMake設定と最小利用例、実施した試験と結果、未確認の条件を報告してください。

## 作業先で確認した実装

- ローカルの `libuicomponents` にコミット `6950e9faee8f210f0f359272cd866d4b765cad22`（`Add retained UI components and classic button rendering`）がある。
- 公開ヘッダーは `<uicomponents/classic.h>`、描画APIは `uic_classic_paint_button(const UicWidgetInfo *, const UicPainter *)`、CMakeターゲットは `uicomponents::classic`。描画側で `UIC_FILL_RECT` と `UIC_TEXT` を処理し、論理座標とクリップを適用する。ラベルは中央揃えで、描画アダプターの既定フォントを要求する。
- 実装元からRelease 7/7、ASan／UBSan 7/7、インストール済みパッケージの利用試験3/3の報告を受け取った。Producer側でも同じ固定コミットから再ビルドし、同件数の成功を確認した。

## Producer側の受入条件

1. 上記コミットからパッケージをビルド・インストールし、独立試作の **Dock Tree** に接続する。描画アダプターでは製品と同じ `caption` フォントを解決する。
2. 1×／2×で、通常・ホバー・押下・無効・フォーカスの外枠、ベベル、面色、フォーカス枠、ラベル位置を基準と比較する。 [比較基準の検証記録](../development/retained-ui-classic-button-2026-12-05.md)
3. マウス・Space・アクセシビリティから同じドック復帰が成立することを、既存の二窓試験で確認する。使ったコミット、試験結果、残る差を記録して一覧を更新する。 [独立試作の手順](../../apps/retained-ui-prototype/README.md) · [汎用UI部品の計画](../plans/macos-ui-components-library-plan.md#4-最初の別リポジトリ作業と完了条件)

## Producer側の受入結果

2026年12月5日、固定コミットのインストール済み `uicomponents::classic` を **Dock Tree** へ接続した。5状態と部分クリップを1×／2×で比較し、計12条件ですべてのRGBA画素が製品の基準と一致した。二窓試験でマウス・Space・アクセシビリティからのドック復帰を確認した。Producerの外部パッケージ版Release、ASan／UBSan、従来構成ReleaseはそれぞれCTest 2/2。 [固定版の受入記録](../development/retained-ui-uicomponents-classic-acceptance-2026-12-05.md)
