# 共用進捗バーの標準Reskia描画

標準版の `ProducerProgressBar` をReskia描画に切り替えた。既存の進捗値、更新タイマーと操作の状態を共用し、比較構成は従来の描画を使用する。先行 `93444fee…` の診断ログには `Classic progress bars` が現れ、候補の同じ書き出し操作では現れなかった。[実装](../../apps/desktop/src/appearance/ProducerLook.cpp)

署名展開候補の実行ファイルは `8ed5617e849607ebef84f2ba4a26aff5c2a750a971d7ab6ff0b39ec410456f11`、ZIPは `b2ae5c301c211b4ddba8cbae6debe181a0a6a1b12b9c6f17a6223921785b72de`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料94ファイルのハッシュおよび展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-progress-standard-2026-12-03.tsv)

- `BandProject.pro` の `Band Host.sgp` から全区間を書き出し、進捗表示中の `Cancel Export` を実行した。英語2×の先行・候補および日本語1×の候補で表示を閉じ、出力先にファイルが残らないことを確認した。
- 同じ起動で0〜3072 tickを書き出し直し、完了表示とステレオ16-bit・48 kHz・96000フレームのWAVを確認した。3本は全バイト一致し、SHA-256は `aa7a37c23a725fdf051d5dbe097c722569b846b08c9ee4b40e687206ae985deb`。作業プロジェクトの内容は試験前後で一致した。
- 日本語1×では進捗バーの初回サーフェス作成失敗を注入し、復旧後の表示、取消しと再書き出しを確認した。試験後に2×へ戻した。
