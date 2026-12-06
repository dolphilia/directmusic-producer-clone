# 部分画像の旧RasterContextの削除

JUCEの描画命令をReskiaの部分画像に変換してJUCEへ合成する試験経路を削除した。入力部品のキャッシュ画像をその経路へ渡す仕組みと、旧コンテキスト専用のタブ影も外した。標準の専用面は `producer_sequence_raster` のReskiaサーフェスを使う。残っているJUCE描画のうち診断名を持つ入口は、`PRODUCER_RESKIA_TRACE=1` でクリップと交差した呼び出しを名前ごとに一度記録する。[残る描画の記録](../../apps/desktop/src/appearance/LegacyPaint.cpp) · [専用サーフェスの構成](../../apps/desktop/CMakeLists.txt)

先行は `f8a55e5d…`、新しい展開候補は `e429df4bec617c892a84c0c82856e49c0e6d09e4f12a506797ad2b8175444866`、ZIPは `8b50e0738f62ceb592abdf067cdbf06f34c002ba9312b62eea1d7ce49690b60b`。標準160件と比較159件のCTestが通過し、候補253ファイルと証拠211ファイルを保管先と照合した。実行ファイルのシンボルと文字列から `RasterContext`、`rasteriseReskiaImage`、`renderReskiaRaster` と `PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TEST_SURFACE_FAILURE` の消失を確認した。動的依存には固定Reskiaが残り、標準のCMakeには `juce_gui_basics` が残る。[保管台帳](../../local/external-storage/juce-retirement-offscreen-raster-2026-12-03.tsv)

- 英語2×・1280×760 ptで、横Timeline、DLS、Wave、Style、Chordmap、AudioPath、Container、ToolGraph、Scriptを同じ素材の別作業コピーから開いた。9画面のAppKit診断PNGが先行と全バイト一致し、両候補で全入力のハッシュを保持した。
- 9画面の起動時には、ドック可能ツールバーの背景、ツールバーボタン、入力欄の枠、スピンボタンの4名を記録した。Settingsと終了確認を開く試行では、設定ページの背景と枠、設定ページのラベル、ダイアログボタン、チェックボックスの4名も記録した。ログはJUCEの描画コールバックでクリップが交差したことを示す。専用面に隠れる描画の判定には画面の重なりと部品状態を照合する。
- 直接起動、LaunchServices、Settings、参照ProjectのOpenパネル、変更後の終了取消しと破棄を確認した。48 kHzのCore Audio callbackで初回12,428、合計35,608の発音フレームを観測し、2回の停止ピークは0だった。
