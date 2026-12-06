# 旧描画の呼び出しを比較構成へ移動

共用の見出し・枠・Zoom・スクロールバーとTimelineのMute・Waveの旧描画を比較構成に移した。標準構成の旧描画ラッパーはコンパイル時に呼び出しを拒否する。製品の標準オブジェクトでJUCEの `Graphics` メソッドを直接呼ぶ翻訳単位は2から0件になった。`LookAndFeel` の継承、JUCE入力コンポーネントとウィンドウの埋め込みpeerが残る。[比較用の描画ラッパー](../../apps/desktop/src/appearance/LegacyPaint.h) · [標準・比較のスタイル](../../apps/desktop/src/appearance/ProducerLook.cpp)

署名済みarm64展開実行ファイルのSHA-256は `fb0a7753c911184315348d30c65a43efad784eeb8ffa4456aa0ab0d3e9ab8aa6`、ZIPは `eaa9c6be670786aaf3b79b9014d43022f09da4d426722fe3dcaff27444a7a3ea`。標準160件と比較159件のCTestが通過した。描画専用70オブジェクトのJUCEヘッダー参照は0件。静的リンク入力は `juce_graphics` が18、`juce_gui_basics` が5で、リンク後のGraphics関連シンボル行は604から584へ減った。[展開候補と監査](../../local/juce-retirement-dec01/appkit-paint-comparison-only-signed.W1ug4I/)

Project Treeを横・縦にスクロールし、展開時から復帰までの4状態で各265,512画素が先行と一致した。日本語1×の狭いDLS Instrumentで縦移動・Region選択・Tab・入力の取消し、英語の浮動LoopでReset・Undoを照合した。横・縦Timelineの各試行でスクロール24回とズーム14回が反映し、48 kHz・24,000 Waveフレーム、1回のループと自然終了を確認した。両試行とも外部コールバックの欠落、ルーティング欠落、期限超過は0件だった。[実機操作と計時](../../local/juce-retirement-dec01/appkit-paint-comparison-only-proof.Rkyc6v/)

候補265ファイルと試験資料435ファイルをCT2000X8へ保管し、SHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-paint-comparison-only-2026-12-04.tsv)
