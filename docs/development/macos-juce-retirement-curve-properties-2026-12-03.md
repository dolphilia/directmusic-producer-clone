# Curve(s)とResetの数値欄

SequenceとPatternのCurve Propertiesが共有するパネルの表、枠、説明、スピンをReskiaで描くよう変更した。19個の時刻・端点・Reset欄の入力をAppKitへ接続した。単一のSequence曲線の開始値と終了値は入力中に更新し、Resetの欄は既存の確定処理を使う。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済み展開アプリのarm64実行ファイルのSHA-256は `155c48a54c9c252019c7a8328e3f0b7a7e2b44bf8ff6072093109ada09587b02`。ZIPは `2e431e790f0c87406e31563c8649850b29135be8ee78831c438f42fb0ae220d1`。標準160件と比較159件のCTestが通過した。展開アプリの署名とファイルを保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-curve-properties-2026-12-03.tsv)

`Controller Proof.pro` の `Curve Proof.sgp` でPBendを選択した。英語2×と日本語1×で時刻と端点の表示、開始値の0→250、Reset 444のEscと321への復帰、スピンの322、UndoとRedo、別起動での2値の復元を確認した。英語2×は診断PNG、日本語1×は初回のサーフェス作成失敗から復旧した状態を採取した。先行候補と新候補の保存SGPは SHA-256 `984ebf35450baa2cd0dc8a8cc4063e913905bba1e78053ebbbfdc0b060e10cc2` で一致した。独立RIFF検査で `seqt` 内のPBendの開始値とReset値だけが変わったことを確認した。

画面とPNGにResetの説明の改行、無符号・負の時刻欄、押しボタンと入力欄を記録した。先行の通常操作ログにあった `Labels` と `Text field background`、`Text field outline` の旧描画は、このPBend経路を実行した候補ログには出なかった。Pattern固有の選択・Variationsと他の画面は別途照合する。

保存を再読込した両候補の0〜6144 tickの範囲WAVは192,000フレーム、SHA-256 `dd29bd38f602b5583206ab7eeda655a87b6f4ce9f76bedd14c490c08dc259892` で一致した。48 kHzのCore Audio callbackで両方とも232,824非零フレームと自然終了を確認した。終了時ピーク、callback欠落、期限超過、ルーティング欠落は各0。音響録音と聴取は未実施。
