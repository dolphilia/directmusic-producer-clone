# JUCE描画退役中のProject Treeとファイルサービスの実窓検証

2026年12月5日、macOS 15.8.3（24H241、arm64）。`apps/retained-ui-prototype` と `apps/library-connection-tests` で検証した。比較基準は12月3日の製品Project Treeの記録。 [退役後の導入計画](../plans/macos-post-juce-integration-plan.md) · [製品のProject Treeの記録](macos-juce-retirement-project-tree-menus-2026-12-03.md)

## 1. Project Treeのメニュー

比較用Projectの親メニュー12項目と区切り7本、`Import` と `Sort Tree` の子メニューを日英で再現した。`Paste` が無効のケースを使い、項目は17 pt、区切りは9 ptで表示する。`SequenceRaster` の `caption` を計測と描画で共有し、ラベルのない区切りはAXの操作項目から外す。ファイル名順とサイズ順は従来と同じ7件で照合した。 [試作のメニュー構成](../../apps/retained-ui-prototype/scene.c) · [描画](../../apps/retained-ui-prototype/project_menu_painter.mm)

| 条件 | 製品の記録（親／子） | 今回の試作（親／子） |
| --- | --- | --- |
| 英語ドック | 216×269／97×53 pt | 218×269／99×53 pt |
| 日本語浮動 | 193×269／124×53 pt | 189×269／113×53 pt |

試作のCTestでは1×／2×のReskia出力から、枠・選択色・無効項目と選択項目の文字色をサンプリングした。640 ptの日本語浮動窓で子メニューが左に開き、子項目の画面矩形・AppKitのヒット先・C側のヒット先が一致した。親子をEscで順に閉じた後の行フォーカス、無効項目の実行拒否、行を置き換えた後の古いAX操作の失効を確認した。幅は保存済みの基準から12 pt以内を試作の回帰条件とした。製品受入では同一候補・同一環境の画像を採取し、残る幅の差と全画素を照合する。

## 2. macOSメニューと浮動Treeの確認シート

- 英語ドックの実窓で `DenseStrips.sgp` を右クリックした。システムのAXクライアントから `Sort Tree` を展開し、3項目と `by Filename` のチェック状態を確認した。親子が開いた状態でmacOSの `View` を開くと保持型メニューが閉じた。`View` のAX取消し後は主窓の `Track workspace` がフォーカスを受け取った。
- 浮動Treeで `Marker name` にフォーカスし、窓の閉じるボタンから実際の `NSAlert` シートを開いた。`Keep Open` で浮動Tree、`Dock Tree` で主窓へ戻り、それぞれ `Marker name` が再び選択された。
- AXの外部クライアントで項目名、有効状態、チェック、展開、フォーカスを観測した。VoiceOver自身の読み上げとナビゲーション、実ディスプレイをまたぐ倍率切替は今後の実機確認に残る。

## 3. FinderとOpen／Save

- Finderで比較素材 `paste/日本語 Segment.sgp` をコピーした。`macos_connections --clipboard-match` で一般ペーストボードを読み、`libfileclipboard` のコンテキストを破棄した後も、受け取ったパスが指定した単一ファイルと一致した。複数・対象外混在の自動試験は専用ペーストボードを使用した。 [比較素材の記録](post-juce-preparation-2026-12-05.md#退役完了候補で使う比較素材)
- 実パネル試験ではアプリをウィンドウ生成前に通常のアクティベーションポリシーに設定し、AppKitのイベントループでシートを処理する。実際のOpenで `日本語 Input.sgp` を選び、Saveで既定の `日本語 Output.sgp` を確定した。コールバックは各1回で、`libatomicwrite` で公開した12バイトは入力と一致した。別試行でOpenとSaveをそれぞれCancelし、出力ファイルが作成されず終了値 `2` になることを確認した。 [接続試験の起動手順](../../apps/library-connection-tests/README.md#明示的に起動する操作試験)

## 構成と残項目

外部ディスク `RTL9210B-CG` 上の `build/retained-ui-project-menu-2026-12-05/` と既存の `build/library-connection-tests-*-2026-12-04/` を使用した。保持型UIはラジオグループ受入時と同じ `libuicomponents`、`libwindowhost`、Clay、Reskiaを使用。ASan構成はリーク検出を無効にした。 [保持型UIの依存と固定版](retained-ui-uicomponents-radio-acceptance-2026-12-05.md#構成と試験) · [ファイルサービスの固定版](../../apps/library-connection-tests/CMakeLists.txt)

| 対象 | Release | ASan／UBSan |
| --- | --- | --- |
| 保持型UI独立試作 | 6/6 | 6/6 |
| 保持型UI独立試作（同梱windowhost） | 3/3 | 未実施 |
| 自作Cライブラリ接続試験 | 8/8 | 8/8 |

今回の接続に追加の公開APIは不要だった。製品への配線、製品候補との画素比較、VoiceOverでの確認を後続の受入に引き継ぐ。
