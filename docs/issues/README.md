# 別リポジトリへの作業依頼

保持型UIの試作や接続試験でライブラリ側の変更が必要になったとき、依頼文からProducerでの受入までを一件一ファイルで記録する。 [保持型UI計画の連携工程](../plans/macos-post-juce-integration-plan.md#別リポジトリへの作業依頼)

| 依頼 | 作業先 | 状態 | 次に行うこと |
| --- | --- | --- | --- |
| [0001 クラシック風の通常ボタン](0001-libuicomponents-classic-button.md) | `libuicomponents` | 受入済み（macOS独立試作） | [受入記録](../development/retained-ui-uicomponents-classic-acceptance-2026-12-05.md)を後続部品の比較に使う |
| [0002 クラシック風のチェックボックス](0002-libuicomponents-classic-checkbox.md) | `libuicomponents` | 受入済み（macOS独立試作） | [受入記録](../development/retained-ui-uicomponents-checkbox-acceptance-2026-12-05.md)を製品Settingsへの接続に使う |
| [0003 クラシック風のラジオボタングループ](0003-libuicomponents-classic-radio-group.md) | `libuicomponents` | 受入済み（macOS独立試作） | [受入記録](../development/retained-ui-uicomponents-radio-acceptance-2026-12-05.md)を製品メトロノーム設定への接続に使う |

## 記録の更新

1. 起票前に一覧を確認する。新しい依頼には連番を付け、目的、作業先、実装範囲、ライブラリ側の試験、Producer側の受入条件を書く。依頼本文は、別のCodexタスクへそのまま貼れる形にする。
2. 状態は **依頼準備中 → 依頼済み → Producer受入待ち → 受入済み** を使う。依頼を渡したら参照先を、実装が揃ったら対象コミット・利用例・試験結果を同じファイルに追記する。既存実装を起点に記録する場合は、確認できた段階から登録する。
3. Producerで接続・検証したら、使用した版と結果を追記し、一覧を更新する。詳細な試験結果は `docs/development/` の記録へリンクする。差が見つかった場合は再現手順と次の作業先を追記する。
