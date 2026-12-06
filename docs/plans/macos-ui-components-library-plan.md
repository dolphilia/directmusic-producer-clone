# 汎用UI部品を独立Cライブラリにする計画

対象はProducerで共用するボタン、チェックボックス、ラジオボタン、選択リスト、コンボボックス、ツールバー、ツリービューなど。退役完了後、`libuicomponents` の作業用コピーを育てながら製品の既存部品を一箇所ずつ置き換える。統合完了後は変更を元リポジトリへ反映する。本書は退役後の導入計画の段階4・5を具体化する。 [導入計画](macos-post-juce-integration-plan.md#5-保持型uiの設計と製品導入) · [保持型UIの設計補足](macos-retained-ui-design-notes.md)

## 1. いつ始めるか

**退役中は部品ライブラリを独立試作し、製品への本格導入は、Project Treeの行メニューで保持型UIの描画・入力・AXの契約を確認した直後から始める。** ボタン類の試作は `libwindowhost` の開発と並行できる。最初の検証は記録用描画先と簡単なホストで行い、浮動ツールバーやTreeを製品へ展開する段階で `libwindowhost` との実窓接続を確認する。 [退役の完了判定](macos-juce-rendering-retirement-completion-plan.md#検証と完了判定) · [OS機能切り出し計画](macos-native-services-extraction-plan.md#1-切り出し工程の位置)

| 時期 | 部品ライブラリ | Producerでの区切り |
| --- | --- | --- |
| JUCE描画退役中 | ボタン・チェックボックス・ラジオグループの操作を棚卸しし、別リポジトリのデモと純C試験を作る。既存の保持型UI試作を参考に、部品へ公開する最小のCコアの契約を作る。 | 退役の比較素材を確認する。製品への切替は退役完了候補の確定後に行う。 |
| 退役完了後・段階4 | 行メニューで共通のフレーム、入力、ポップアップ、フォーカス復帰とAXの契約を検証する。 | Project Treeの `Sort Tree` をドックから浮動へ広げる。行メニューとTree本体を別の移行単位にする。 |
| 段階4の受入直後 | 作業用コピーを試作に静的リンクし、基本部品の単体試験とパッケージの利用試験を揃える。 | 最初の候補はSettingsの `Workspace Toolbar` チェックボックス1個。マウス、Tab／Space、AX、設定の別起動復元を照合する。次に確認フォームのボタン組やラジオグループを一画面ずつ移す。 [既存のSettings試験](../development/macos-juce-retirement-checkbox-2026-12-03.md) |
| 段階5 | 選択リスト、選択専用コンボ、ツールバー、Treeの順に、必要な表示・入力の共通部分を追加する。 | 代表画面ごとに同じ操作を照合して広げる。編集可能なコンボは標準入力欄の接続とIMEの受入を先に確認する。 |

## 2. 別リポジトリの境界

UIリポジトリ一つに **保持型UIコア、部品集、クラシック外観の三つのCMakeターゲット**を置く。依存は `uicomponents::classic → uicomponents::widgets → uicomponents::core` とする。統合期間中は作業用コピーを直接編集し、その静的ターゲットを利用する。 [作業用コピーの運用](macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業) [構成の採用記録](../decisions/0008-uicomponents-classic-appearance.md) · [現行の保持型UI試作](../../apps/retained-ui-prototype/README.md)

| 担当 | 所有するもの |
| --- | --- |
| 保持型UIコア | 部品IDと寿命、ツリー、入力配信、フォーカス、クリップ、表示順、ポップアップ、確定フレーム。描画・ヒット判定・AXの共通基盤。 |
| 汎用部品ライブラリ | ボタンの確定、チェックの切替、ラジオの排他、コンボの選択、Treeの行操作など、部品単位の操作規則。ラベル・アイコン・有効状態・選択を受け取り、値の変更や実行要求を通知する。 |
| クラシック外観 | 色、余白、書体の役割、ベベル、押下時の位置、フォーカス枠を共通化し、部品の状態から描画命令を生成する。 |
| レイアウト・描画・OSのアダプター | Clayは配置、Reskiaは計測と描画、`libwindowhost` とネイティブホストは窓・ビューの提示とOSの入力を扱う。ネイティブ文字欄やアクセシビリティの公開はホスト側へ接続する。 |
| Producer | 外観の選択、製品固有のラベルとアイコン、画面構成、文書・再生・Undo・設定値の正本、コマンド実行。ツールバーのコマンド構成・ドック規則、TreeのProject階層と参照関係、ファイル取込みを管理する。 |

部品の公開ヘッダーはCの型と不透明ハンドルを使う。マウス・キー・AXのどの入口から操作しても同じ部品アクションを通る。押下・ホバー・候補のハイライトはUIが保持し、確定値はProducer側のコマンドが反映する。外部から値を設定する操作とユーザーの変更通知を区別し、コールバックで部品が削除されても古いIDから別の部品を実行できないようにする。 [現行ボタンの描画状態](../../apps/desktop/src/appearance/ClassicButtonPaint.h) · [AppKitの共用部品と入力](../../apps/desktop/src/appearance/ClassicDialogControls_mac.h)

## 3. 移す順番と部品ごとの受入

| 順 | 部品 | 初回に抽出する範囲と受入条件 |
| --- | --- | --- |
| 1 | ボタン・チェックボックス・ラジオグループ | ラベル／アイコン、押下・フォーカス・無効、クリックとキー、AXのロールと実行、選択状態とグループ内の排他。領域外での解放と取消し、無効時の入力、外部からの値更新、ユーザー通知が一度だけ発生することを試す。混合状態が必要な画面は別ケースで照合する。 [共用ボタン](../development/macos-juce-retirement-button-input-hosts-2026-12-04.md) · [ラジオの既存試験](../development/macos-juce-retirement-palette-radio-2026-12-03.md) |
| 2 | 単一選択リストと選択専用コンボ | 項目ID・ラベル・有効状態、候補一覧のスクロール、開閉、確定／取消し、復帰フォーカス。空リスト、長い日英ラベル、候補削除、開いたままのモデル更新、狭幅と画面端を試す。コンボは行メニューで確認したポップアップ管理を再利用する。 [共用コンボの既存試験](../development/macos-juce-retirement-classic-combo-popup-2026-12-04.md) |
| 3 | ツールバー | ボタン・コンボ・区切りを並べるコンテナとして実装する。狭幅時の行送り、配置、キー移動、ホストのクリップを試す。ドックから浮動への移動、ドラッグ取消し、配置保存は既存のProducerの作業領域と窓ホストを通して照合する。 [現行のStandardツールバー](../../apps/desktop/src/appearance/NativeStandardToolbar_mac.mm) · [浮動Synth Status](../development/macos-juce-retirement-native-synth-palette-2026-12-04.md) |
| 4 | ツリービュー | 外部モデルから安定した行IDと親子関係を受け取り、可視行、開閉、選択、キー移動、スクロール、行メニューの起点を扱う。並べ替え・削除・再ドックの後も選択と操作対象を照合する。Project文書の改名・貼り付け・ドロップの意味は既存コマンドへ委譲する。表示行の再利用は実際の件数で計測して判断する。 [現行のProject Tree行API](../../apps/desktop/src/appearance/AppKitProjectTreeRows.h) · [行メニューの受入](../development/macos-juce-retirement-project-tree-menus-2026-12-03.md) |

編集可能コンボ、テキスト入力、スピン、スライダー、複数選択の表は、その画面の入力契約と試験素材が揃った段階で追加する。特にIMEの未確定入力、連続操作のプレビューと確定、Undo単位、長い一覧での選択維持を分けて照合する。Timelineの鍵盤・拍線・波形は専用部品として保持し、共通のボタン、スクロール、メニューなど実際に共用する部分から接続する。 [編集可能な文字入力の導入方針](macos-post-juce-integration-plan.md#42-libimebridge-はカスタム編集ビューで採用する) · [コンボの現行接点](../../apps/desktop/src/appearance/NativeToolbarChoice.h)

## 4. 最初の別リポジトリ作業と完了条件

最初の依頼の **`uicomponents::classic` の通常ボタン**は、macOSの独立試作で受入済み。固定コミット `6950e9faee8f210f0f359272cd866d4b765cad22` を **Dock Tree** に接続し、1×／2×の画素と操作を照合した。この結果をチェックボックスとラジオのクラシック化を進める際の比較基準にする。 [実装依頼と受入条件](../issues/0001-libuicomponents-classic-button.md) · [固定版の受入記録](../development/retained-ui-uicomponents-classic-acceptance-2026-12-05.md)

依頼0002の通常の二値チェックボックスは、macOSの独立試作で受入済み。固定コミット `15f58e98ee7170921c1a8e5173f6294b6fa2f8ea` をテスト用の **Enable Workspace Toolbar** に接続した。現行製品との1×／2×の画素比較と、設定値反映時の無通知・操作時の一度限りの通知を確認した。 [依頼0002と受入条件](../issues/0002-libuicomponents-classic-checkbox.md) · [受入記録](../development/retained-ui-uicomponents-checkbox-acceptance-2026-12-05.md)

依頼0003のクラシック風ラジオグループは、macOSの独立試作で受入済み。固定コミット `879210d7ca1afee7ed56f204c4bf31a8fdd02868` を **Record Only／All Playback** の二択フォームに接続し、1×／2×の画素、排他選択、フォーカス、設定の確定・取消しを確認した。 [依頼0003と受入条件](../issues/0003-libuicomponents-classic-radio-group.md) · [受入記録](../development/retained-ui-uicomponents-radio-acceptance-2026-12-05.md)

1. **単独利用。** クリーン構成・ビルド・CTestを通し、別の最小CMakeプロジェクトから公開ヘッダーとエクスポートしたターゲットを使えることを確認する。OSに依存しないCと、各OSの表示・入力の動作実績は分けて記録する。
2. **動作の合同試験。** マウス、Tab／Space、AXで状態とアクションが一致する。無効・取消しと、操作途中の部品削除・窓切替を確認する。外観は日英・狭幅・1×／2×で、文字・枠・クリップ・フォーカスの位置を照合する。
3. **既存製品との比較。** 退役後の製品試行は作業用コピーからビルドした静的ライブラリを一箇所へ接続する。文書や設定の値、コマンドの実行回数、AX、再起動後の結果を退役完了候補と比較する。受入後に同種の部品を増やす。 [比較素材と実機試験の範囲](../development/post-juce-preparation-2026-12-05.md)
