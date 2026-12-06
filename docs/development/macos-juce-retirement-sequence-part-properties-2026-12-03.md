# Sequence Track PropertiesのPart

PartのNameとPChannelをAppKitの読取り欄、見出し、Pickup Bars・Extension Barsの値とExtra Bars枠をReskiaへ移した。Changeから既存の `Set Extra Bar Length` を開き、対象Partの照合、編集履歴と親ボタンへ戻る処理を引き継ぐ。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `71694a54…`。署名展開候補の実行ファイルは `36cc290943678384b54284d9438dd06b2ac8993dde3d68d19cff2c8a6288f54e`、ZIPは `1c85a7ad96dfc014b8108e9785818163b31dbc7c650c7d201ce8aa29d69b752d`。標準160件・比較159件のCTestが通過した。保管先で候補と操作資料の内容、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-sequence-part-properties-2026-12-03.tsv)

`PickupLength.pro` の `Segment1.sgp` でPChannel 1、Pickup 0、Extension 2を確認した。ダイアログに3を入力してEscで取り消し、親のChangeへフォーカスが戻ることを日英で照合した。続いて3を確定し、Undo／Redo、保存と別起動を確認した。英語2×は親の診断PNG、日本語1×はPartの説明面の初回失敗と復旧を採取した。日英と先行の保存SGPは全バイト一致し、SHA-256は `ad46f2b639beb69596e0a20dfea579e61e426e7a32ad15b217ed414500ce430f`。独立RIFF検査ではPChannel 1の `qExB` のExtension Barsが2から3へ変わった。
