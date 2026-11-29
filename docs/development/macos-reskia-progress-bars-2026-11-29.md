# 書き出しとStylePlayerの進捗表示をReskiaで描画

共通LookAndFeelの進捗を、既存のクラシック配色による沈み枠・濃紺の矩形・進捗に応じた文字色に揃えた。進捗率が決まっている場合は塗りの幅を更新し、未確定の間は同じ枠内でブロックを動かす。既存の進捗コンポーネントが更新と状態表示を受け持ち、Cancel Exportや試聴の開始・停止は既存のコマンドを使う。[共通描画](../../apps/desktop/src/appearance/ProducerLook.cpp) · [残存描画の台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

通常構成とReskia構成のarm64 Releaseを構築し、CTestは各159件成功した。署名を検証した同じ候補での比較。実行ファイルSHA-256は `9b7b7b3b74513010e54c57d8c51954cb112e01d1cbe2e265d68928c046f0787f`。外部証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/remaining-progress/`。操作画像、入出力、音声状態はチェックアウトの `local/reskia-remaining-progress.lJ7UlL/{juce,reskia}/`。同じ日本語・Retina 2倍・900 ptのJUCE窓で共通部品の描画設定を切り替えた。

## 範囲WAVの進捗と取消し

前回の長時間試験で用いた `local/evidence/r4-audio-export/gui/` のProjectと子文書4件を別々に複製した。 `Band Host.sgp` のSHA-256は `24e9dc2d01b2b2865e3e808b708f45963fca3308f3eaddb312a87655fe37c52c`。Command＋Option＋Eで0〜1,536,000 tickの書き出しを開始し、表示中の進捗を10回撮影した。更新に応じて濃紺の領域が伸びた。スクリーン座標 `(329,148)` のCancel Exportで終了し、出力と一時ファイルの不在を確認した。

両方式で0〜3,072 tickを再度書き出し、48 kHzステレオ16-bit、96,000フレームの非無音WAVが全バイト一致した。SHA-256は `aa7a37c23a725fdf051d5dbe097c722569b846b08c9ee4b40e687206ae985deb`。5入力のハッシュを維持した。画面とログは `initial/progress-*.png`、`cancelled.png`、`completed.png`、`runtime.log`。開始直後・取消し中の短い区間にだけ現れる未確定ブロックの時系列比較は追試項目として残す。[長時間書き出しの基準](reconstruction-r4-audio-export-2026-11-11.md)

## StylePlayerの試聴と停止

`local/evidence/r5-styleplayer/gui/StylePlayer Proof.pro` と参照一式を別々に複製した。StylePlayerで既定のTwo PatternsをPlay Previewし、1.6秒後に撮影してからStop Previewで止めた。StylePlayer窓 `(210,65,570,571)` ptで、Playは `(495,511)`、Stopは `(649,511)`。塗りの比較領域の濃紺画素は、両方式とも試聴前0・試聴中540・停止後0。続けてCancelし、入力ハッシュを維持した。

実機Core Audioの48 kHz出力で両方式の試聴・停止を確認した。ピークは0.0213387。手動停止のタイミングが異なり、非ゼロ97,235／98,259フレーム。レンダー期限超過・外部コールバック欠落は各0件だった。Reskiaの両画面で `Classic progress bars: Reskia CPU raster` を記録した。画像、状態JSONと集計は `style/initial/`、`style/repeat/`、`progress-pixels.json`。[StylePlayerの既存受入](reconstruction-r5-styleplayer-2026-11-11.md)
