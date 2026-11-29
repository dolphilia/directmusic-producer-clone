# CC開閉とズームボタンのReskia比較

共通の開閉ボタンとズームボタンを `PRODUCER_RESKIA_CONTROLS` に接続した。ズームボタンのスクロールバー用の面とアイコンを描く。通常用は既存テーマのボタン背景とReskiaのアイコンを使う。Timeline内で一部の開閉表示を手描きする箇所は共通の描画を再利用しており、Timeline全体の移行時に照合する。[共通部品](../../apps/desktop/src/appearance/ProducerLook.cpp) · [台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

通常構成とReskia構成のarm64 Releaseをビルドし、CTestは各159件成功。同じ署名済み試作候補の実行ファイルSHA-256は `7504da31b6230b6fbbdeafde5866625087081f1dc6ce575e53fd14660e45d`。 `Capture Notes.sgp` を別々に複製した。入力SHA-256は `be602a8e33c58fd70a12b9d8221a8e984fabeebc3cd65983109c8cd115ab6fe2` で操作前後に一致。日本語・Retina 2倍・900 pt・JUCE窓で、共通部品の描画設定だけを変えた。外部証拠は `scratch/reskia-sequence.s3AFs8/remaining-disclosure-zoom/`。作業コピー・押下中の画像・状態JSONはチェックアウトの `local/reskia-remaining-zoom.bHJZv7/{juce,reskia}/`。

- CCの開閉ボタンをスクリーン座標 `(913,418)` で押したまま撮影し、解放後にPitch BendとExpressionを表示した。別試行では開いた後でもう一度押して折りたたんだ。開閉ボタンの通常・押下中の比較領域1,672画素、展開・折りたたみ後のCC領域299,700画素は両方式でそれぞれ一致した。
- 水平ズームの拡大を `(918,617)` で保持してから解放した。画面上の倍率は両方式とも0.375→0.46875、縮小で0.375に戻った。表示左端と編集カーソルは0 tickを保持した。押下中の比較領域1,296画素のうち599画素に色差があり、差は主に背景のグラデーションで、各色チャンネルの最大差は40。押下時のアイコンの移動、配置、クリック操作を照合した。
- ログに `Disclosure buttons: Reskia CPU raster` と `Zoom buttons: Reskia CPU raster` を記録した。 `control-pixels.json`、`juce-operations.log`、`reskia-operations.log` で描画・操作結果を照合できる。
