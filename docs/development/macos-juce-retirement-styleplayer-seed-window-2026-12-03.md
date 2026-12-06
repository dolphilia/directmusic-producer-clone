# StylePlayerとEdit Variation SeedのAppKit窓

StylePlayerのボーダーレス窓とEdit Variation Seedのタイトル付き窓をAppKit所有に移した。StylePlayerのタイトルドラッグは共用のAppKit窓に接続した。両画面は既存のReskiaの本文とAppKit入力、生成・履歴・プレビュー処理を使う。[StylePlayer](../../apps/desktop/src/editors/StylePlayerDialogNative.cpp) · [Edit Variation Seed](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `b85fa2ea…`。署名展開候補の実行ファイルは `d9bbe064058598667f94d50d79eac9d42a8944995c4e59395511236600b6d262`、ZIPは `69bbd8e6a5c200cc712346af4244ce59a26f5ecae0fbc451d5ce0ed1587d837b`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料477ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-styleplayer-seed-2026-12-03.tsv)

- StylePlayerの英語2×で、窓を右へ43 pt、下へ31 ptドラッグして元の位置に戻した。候補一覧のEsc、Tab順、AboutからSegment Nameへ戻るフォーカス、Close、フォームの診断PNGを照合した。
- 日本語1×ではStylePlayerの初回描画失敗から復旧し、固定Seed 12345・Variation 2で試聴、Compose、保存、別起動を確認した。48 kHzのCore Audioは試聴中に発音し、Stop Preview後のピークと外部コールバック欠落、描画期限超過は0だった。先行と既存の生成基準に対し、Segmentと埋め込みBandの生成GUIDを除くSGPが全バイト一致した。GUIDをマスクしたSHA-256は `ad2e2673cbe2adfcdefcdd963dc4bb0e42ea93e61853a4e2963e46d271652b2f`。
- Edit Variation Seedは英語2×で選択済みの1、Tab、取消し、0と4,294,967,296の警告とフォーカス復帰、診断PNGを確認した。日本語1×では初回失敗から復旧した後、4,294,967,295を保存して別起動した。保存SGPは先行と全バイト一致し、SHA-256は `c9b5e7a03f461bbd3c37fc9f21426e2350d5a5b73f201e14e7dbae357bf1bce1`。試験後に2×へ戻した。

同じ候補の標準リンク入力には `juce_graphics` の2オブジェクトと `juce_gui_basics` の5オブジェクトがある。headless音声ホストの入力は3オブジェクトで、`juce_gui_extra` とGUI付き `juce_audio_processors` のリンク入力は0件だった。署名展開ファイルの未stripシンボルでは `Graphics`、`ComponentPeer`、`Component`、`AlertWindow` を確認した。標準構成からの除去は最終退役へ引き継ぐ。
