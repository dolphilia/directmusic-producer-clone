# 共用Properties行の通常入力

共用行の単一行入力を `ClassicTextInput` に接続した。数値や選択欄をすでに移した行では既存のAppKit入力を使う。確定とフォーカス移動の条件は各行の設定を使う。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

署名済みarm64の展開実行ファイルのSHA-256は `845984b3814fb5dcaca2084be8d7b2c18554d7c31dbe5edce49682e25e14962b`。ZIPは `98a9be086f5ad22d0bcb79959a841097a4178fb491d98d1c20eabafe2915a048`。標準160件と比較159件のCTestが通過した。展開アプリの署名と全ファイルを保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-property-editable-rows-2026-12-03.tsv)

`Controller Proof.pro` の `Curve Proof.sgp` を開き、PBendレーンのPropertiesでPChannel 1を選択した。英語1280 pt・2×、日本語900 pt・1×と先行候補で、キー入力中のファイルを保持し、ReturnでPChannel 2を確定した。UndoとRedoのファイルを比較した。別プロセスではPChannel 1のPartを閉じてPChannel 2側を展開し、同じ曲線から値を表示した。保存SGPのSHA-256はいずれも `2442a23b79697445851e3d3042ee26a2ee31b6e3729b0e60c3ea8c14fd32128f`。独立RIFF検査で唯一の差は `seqt` 内の曲線レコードのPChannel、チャンク本体のオフセット96で0→1。先行の入力はAX上で `AXTextArea`、移行後は `AXTextField` として取得した。

再読込した保存で0〜6144 tickの範囲WAVを書き出した。先行と新候補に共通のPCM SHA-256は `f56148531ea75e6b3c6ef115cf34ddeddc995a128d8e97bf8990d7a19a09ac0e`、192,000フレーム。48 kHzのCore Audio callbackでは両方とも233,835非零フレームを計測して自然終了した。終了時のピークは0、callback・期限・ルーティングの欠落は各0。音響録音と聴取は未実施。

同じPBendの通常プロセスには `Labels`、`Text field background`、`Text field outline` の旧描画が記録された。個別のCurve編集パネルが持つ時刻・端点・Reset欄と、他のPropertiesの案内文の移行を引き継ぐ。
