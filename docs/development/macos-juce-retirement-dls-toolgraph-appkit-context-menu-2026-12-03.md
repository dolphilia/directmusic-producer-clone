# DLS RegionとToolGraphグループのAppKitメニュー

DLS InstrumentのRegionとToolGraphのPChannel GroupのメニューをAppKitのViewまたはパネルに移した。22 ptの項目と9 ptの区切り、Groupのショートカット表示、無効項目を共用する。既存のRegion選択やGroup編集の前に、対象または文書リビジョンを確認する。[DLS Region](../../apps/desktop/src/editors/DlsEditor.cpp) · [ToolGraphのGroup](../../apps/desktop/src/editors/ToolGraphEditor.cpp)

署名済みarm64展開実行ファイルのSHA-256は `5ed5179e43dcfa88e48165c5575a47ba9fa64b03aac798dd0bc287420a88aea8`。ZIPは `424afe702be839c376fe58fe9ae1254102c4ea5583841d2df3bb8b133bf4a9cf`。標準160件と比較159件のCTest、保管先の署名、パッケージ253件と実行資料104件を照合した。[保管台帳](../../local/external-storage/juce-retirement-dls-toolgraph-appkit-context-menu-2026-12-03.tsv)

- DLSの `S3 Study.pro` でC5〜E5のRegionを右クリックした。単一Regionで無効な3項目、2つの区切り、Esc後の再表示、同じRegionのPropertiesへの遷移を日英で照合した。[英語](../../local/juce-retirement-dec01/appkit-dls-toolgraph-owner-proof.jJjCSJ/dls-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-dls-toolgraph-owner-proof.jJjCSJ/dls-ja1/)
- `Container ToolGraph Proof.pro` の `Velocity Order.tgp` でグループ1からAdd/Remove PChannelsを開いた。英語でクリック、日本語で下キーとReturn、両方でEscを確認した。ツール列のEdit Tool Propertiesも開き直して取り消した。[英語](../../local/juce-retirement-dec01/appkit-dls-toolgraph-owner-proof.jJjCSJ/toolgraph-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-dls-toolgraph-owner-proof.jJjCSJ/toolgraph-ja1/)
- 英語2×のDLSメニューは168×132 pt、グループメニューは252×110 pt。両メニューの専用PNGは先行と全バイト一致した。日本語1×では両方の初回描画失敗と復旧を確認した。各試行でProject一式のハッシュは一致した。[先行候補](macos-juce-retirement-dls-toolgraph-context-menus-2026-12-03.md)
