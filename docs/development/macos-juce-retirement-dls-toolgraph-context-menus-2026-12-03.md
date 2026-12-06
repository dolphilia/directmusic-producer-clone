# DLSとToolGraphのコンテキストメニュー

DLS鍵盤上のRegion、ToolGraphのPChannel GroupとTool列で開く3つのメニューを共用Reskia面へ移した。Regionの選択、Toolの入替えや登録、PChannelの割当は既存アクションが扱う。[DLS](../../apps/desktop/src/editors/DlsEditor.cpp) · [ToolGraph](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

署名済み展開アプリのarm64実行ファイルのSHA-256は `2a8e692840cc996e72e09e1e32a6be27f32b9b282bbd5683f8d1642dfb322fc5`。ZIPは `2a0aff2cf810578b32def55c770da1ade776972f940a29488594b7b98ee6540d`。標準160件と比較159件のCTestが通過し、保管先の署名と全ファイルを照合した。[保管台帳](../../local/external-storage/juce-retirement-dls-toolgraph-context-menus-2026-12-03.tsv)

- `S3 Study.pro` のInstrument 1の鍵盤で、C5〜E5のToneを右クリックした。Esc後にRegionを選び直し、Propertiesを選ぶと同じC5〜E5のRegion Propertiesが開いた。単一Regionの素材ではDelete Regionは無効だった。英語2×で専用PNG、日本語1×で面の初回失敗後の復旧を確認した。
- `Container ToolGraph Proof.pro` の `Velocity Order.tgp` で、PChannel Group 1からAdd/Remove PChannels、Velocity Pairの列からEdit Tool Propertiesを開き、どちらもEscで閉じた。英語2×で専用PNG、日本語1×で両ポップアップの初回失敗と復旧を照合した。
- すべての操作でProject一式のハッシュを保持した。移行後の両メニューの実行ログで旧ポップアップの描画種別は出なかった。
