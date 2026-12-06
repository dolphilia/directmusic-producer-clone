# Propertiesの共用入力行

共用の `ProducerProperties::Row` から標準の旧テキスト部品を外した。単行・複数行・選択欄を既存のAppKit入力に接続し、文字欄と候補一覧へ同じ入力矩形を渡す。スピンは既存の編集コマンドを使う。標準のコンパイル済みオブジェクトに旧 `Row::Text` のvtableは0件。専用数値欄を支える `PropertyNumberEditor` と共用本文の埋め込みpeerは引き継ぐ。[共用行](../../apps/desktop/src/editors/ProducerProperties.cpp) · [シンボルとリンク監査](../../local/juce-retirement-dec01/appkit-properties-row-input-signed.jIfX3J/linkage/)

署名済み展開候補のarm64実行ファイルは `d284576890d40c30419706a80ec8d9c155ac3185ae31a00016f30882c78e9c8d`、ZIPは `8b17ba0715b213e65d6751f72e7b695ab830c61b38add1df4cd704dfc66e9fb5`。標準Releaseは160件、比較構成は159件のCTestが通過した。製品は `juce_graphics` 18、`juce_gui_basics` 5オブジェクトを静的にリンクする。[候補とCTest](../../local/juce-retirement-dec01/appkit-properties-row-input-signed.jIfX3J/)

SegmentとToolGraphは英語2×、Containerは日本語2×でInfoを開いた。SubjectのEscとTabでの確定、Version 4と複数行Information、Undo／Redo、保存・別起動を照合した。SegmentではVersion 4、Edit GUID、Information間のTab・Shift+Tabを確認した。GUID窓は表示されたが、独立窓を名前で取得するAX検査が通らなかったため、今回の再試験はInfoの入力とフォーカスまでを対象とした。Segmentは1×往復と820×764 pxの診断PNGも採取した。破損したVersionは4欄とも空の読み取り専用となり、警告を表示し、保存後も元のバイトを保持した。[Segment](../../local/juce-retirement-dec01/appkit-properties-row-input-proof.zaLh74/segment-en2-input/) · [ToolGraph](../../local/juce-retirement-dec01/appkit-properties-row-input-proof.zaLh74/toolgraph-en2/) · [Container](../../local/juce-retirement-dec01/appkit-properties-row-input-proof.zaLh74/container-ja2/) · [破損Version](../../local/juce-retirement-dec01/appkit-properties-row-input-proof.zaLh74/malformed/)

保存SGP、TGP、COPは先行の同じ操作と全バイト一致した。SHA-256はSGPが `c3869e55ad8accda3e25c43164d8f1545105744000b63fd3c8c61fc9b311a56c`、TGPが `0eb7b2267501a88fb2fcc51ac7c975c2ca43d59f4de906bddc7163e878d3c889`、COPが `356c46fff6b98f4dabefa6b5cae5a2903177cf78d4d2200d793f46b6e83eeee2`。[保存ハッシュ](../../local/juce-retirement-dec01/appkit-properties-row-input-proof.zaLh74/saved.sha256) · [比較した先行操作](macos-juce-retirement-document-info-form-2026-12-02.md)

英語2×の `Tempo Boundary.sgp` では同拍の96.50／120.00、仮入力のEsc、111.75のTab確定、拍子の変更・取消し、Undo／Redoと別起動を照合した。Tempoだけの変更と拍子も変更したSGPは先行候補と全バイト一致し、独立RIFF検査でTempo 96.50／111.75、6/8境界6,912 tickを確認した。別起動した両候補を48 kHzのCore Audioで再生し、停止後のピーク、配送・コールバック・期限超過の欠落は各0件だった。[Tempoの実行ログと独立検査](../../local/juce-retirement-dec01/appkit-properties-row-input-proof.zaLh74/tempo/)

候補264件と検証資料386件をCT2000X8へ保管し、全件のファイルハッシュと展開バンドルの署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-properties-row-input-2026-12-04.tsv)
