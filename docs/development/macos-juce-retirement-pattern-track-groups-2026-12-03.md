# 内蔵Pattern TrackのTrack Group AssignmentとFlags

Track Groupの欄と32件の選択一覧をReskiaとAppKitに接続した。Track Groupの説明と空状態をReskiaで描き、Flagsの区画とPartのグループ枠に共用のReskia描画を使う。グループ割当、Enable Play、履歴と保存は既存の編集処理を使う。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `6f828a2b…`。署名展開候補の実行ファイルは `d158b28b1110f1dd071ef8066a0e783235a926bd251629a4e57e2842c16c7473`、ZIPは `632d8fefa195cc1c81982c1f6fc0e301e9eca933f86b08146950022f27b54279`。標準160件と比較159件のCTestが通過し、保管先で候補253件と試験資料411件の内容、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-pattern-track-groups-2026-12-03.tsv)

- `Project2.pro` の `Segment1.sgp` で、英語2×・日本語1×と先行の英語2×を比較した。候補一覧で3から上の2へ移動し、Escで取り消して3のまま保存値が変わらないことを確認した。続いてReturnで2を確定し、FlagsでEnable Playを無効にした。Undo／Redoと、別プロセスでグループ2・Enable Playオフが復元されることを照合した。日本語1×では説明面の初回作成失敗を注入し、復旧後に同じ編集を確認した。
- 独立RIFF検査ではGroupの確定で `trkh` のグループマスクが4から2へ、Enable Playの無効化で `trkx` の先頭バイトが50から34へ変わった。保存・Redo後のSGPは日英と先行の全件で一致し、SHA-256は `b6eb4e9fcef476e6d288fc5f0ceb3895305dbe424e561885bfa8953d799de1be`。再生の確認は同じ素材の統合試験へ引き継ぐ。[独立検査・画像・ログの保管先](../../local/external-storage/juce-retirement-pattern-track-groups-2026-12-03.tsv)
