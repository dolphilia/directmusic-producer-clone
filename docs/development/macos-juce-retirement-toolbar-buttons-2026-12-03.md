# ツールバーボタンの描画

標準の `ProducerToolbarButton` のアイコン、文字、ホバー・押下・選択・フォーカスの外観を専用のReskia面へ移した。既存のSVGと有効・無効時の配色をReskiaから描画する。ボタンの入力、アクセシビリティとアクションには既存の部品を使用する。比較構成では従来の描画経路を使う。[ボタンの描画と入力](../../apps/desktop/src/appearance/ProducerLook.cpp) · [SVGと配色](../../apps/desktop/src/appearance/IconAssets.cpp)

先行は `ff5daa69…`、展開した署名済み候補は `ec5d86b4bad6ec8ca904f16355f37ec258b6fce306e5b694972b95770001af99`、ZIPは `bca6f8233b2724feed1ca11ef51b36194bf2d20fd06355d50ccd6852055e0555`。標準160件と比較159件のCTestが通過し、候補253ファイルと証拠167ファイルを保管先と照合した。先行の通常実行に出た `Toolbar buttons — JUCE drawing` は新候補の同じ操作のログから消えた。[保管台帳](../../local/external-storage/juce-retirement-toolbar-buttons-2026-12-03.tsv)

- 英語2×の `Meter Study.pro` で、無効のStop at Next Beatと有効のPlay From StartをAXで確認し、通常、ホバー、押下と再生後の表示を採取した。ホバーと押下で画素が変わった範囲は先行と一致した。2560×1576 pxの全窓比較では、通常状態で14,792画素が異なった。押下から再生と停止を確認し、両候補の48 kHz callbackで非ゼロ58,705フレーム、停止ピーク0、監視欠落0件だった。
- 英語2×でStandard、日本語1×でTransportのドック移動と再ドックを照合した。日本語の実行後に2×へ戻した。新候補でWAV収録の出力先を指定し、再生・停止して48 kHzステレオの162,816フレームを保存した。
- ボタン面の初回障害を試験切替で発生させ、AppKitの状態表示ログ、同一起動でのホバーと押下、48 kHz再生と停止を確認した。
