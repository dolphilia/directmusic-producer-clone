# macOS製品の文字入力欄とlibimebridgeの採用条件

2026年12月6日。退役後のmacOSデスクトップにある文字入力欄を調べた。製品が文字列、選択、未確定文字列を直接管理するカスタムテキストエディターは見つからなかったため、段階3の製品導入は保留する。 [導入計画](../plans/macos-post-juce-integration-plan.md#42-libimebridge-はカスタム編集ビューで採用する)

| 入口 | 編集とIMEを担う実装 |
| --- | --- |
| Output Statusの改名、Project Treeの改名、新規作成の名前欄 | `ClassicTextInput` の `NSTextField` とフィールドエディター。文字数制限を扱う派生 `NSTextView` は `super` に未確定入力を渡す。 [名前欄](../../apps/desktop/src/appearance/OutputChannelNameWindow_mac.mm) · [文字入力](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm) |
| Script Source | `NSScrollView` 内の `NSTextView` が編集を担う。未確定中の変更は製品の文書に反映せず、確定後に通知する。 [Script Source](../../apps/desktop/src/appearance/ScriptSourceInput_mac.mm) |
| Propertiesの数値欄 | `NSTextField` と `NSFormatter`。編集中の選択は標準フィールドエディターが持つ。 [数値欄](../../apps/desktop/src/appearance/PropertyNumberInput_mac.mm) |

退役完了Releaseでは、PChannelの名前欄で日本語の変換開始、Escでの取消し、再入力で確定した「日本語」の別起動復元を確認済み。独立接続試験は、AppKitの入力クライアントに未確定・確定を送って照合する。カスタム欄を導入する段階で、実際の入力ソースによる操作と、文書や窓を切り替えた後の遅延入力を同じ画面で確認する。 [PChannelの実操作](macos-juce-retirement-release-2026-12-06.md#表示と編集) · [接続試験の再現手順](../../apps/library-connection-tests/README.md#明示的に起動する操作試験)

独立接続試験の通常8件は通過した。キーウィンドウ版は試験アプリの起動を完了してからイベントを処理し、タイトルバーを選んで前面にすると実行できた。日本語の未確定入力を取り消すと文書・選択・リビジョンが元に戻り、再入力で確定した。絵文字を含む選択範囲と、窓を20×10 pt動かした後の候補位置も照合した。 [実ウィンドウの試験ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-document-save.HBLZQdPg/ime/>)
