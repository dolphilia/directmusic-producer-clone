# 共通の表見出しとラジオボタンをReskiaで描画

`ProducerTableHeaderLook` の背景・列と、`ProducerRadioButton` の円・状態・ラベル・フォーカス表示を `PRODUCER_RESKIA_CONTROLS` に接続した。共通クラスを継承する表で別に描いている見出しや、別実装のラジオは個別の台帳に残る。[共通部品の実装](../../apps/desktop/src/appearance/ProducerLook.cpp) · [残存描画の台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

通常構成とReskia構成のarm64 Releaseをビルドし、CTestは各159件成功。署名を検証した同じ試作バンドルで、実行ファイルSHA-256は `d41f172000b0b25f6ac16aeb776f7f72a41cc09d4f04dd98a60fbbc6e1ce582d`。外部の証拠は `scratch/reskia-sequence.s3AFs8/remaining-shared-controls/`、試行はチェックアウトの `local/reskia-remaining-controls.vMcywp/{juce,reskia}/`。同じ日本語・Retina 2倍・900 ptのJUCE窓で `Start Length Proof.pro` の別コピーを開いた。各試行の3入力ファイルはすべて同じハッシュで始まり、操作の前後で一致した。

- Command＋コンマで設定を開き、ショートカットを選んだ。設定窓 `(188,167,614,338)` ptで、列見出しのスクリーン座標 `(548,229)` にマウスを移し、450 ms押したままにもした。タイトルの配置と見出し背景の通常・ホバー・押下を確認した。状態別の背景の比較領域8,640画素と境界の比較領域が両方式で一致した。ラベルには輪郭の画素差があった。
- 設定の「オーディオ / MIDI」から「MIDI・再生設定」を開いた。`(211,155,568,363)` ptのダイアログでDevice Defaultを確認した後、44 kHzを `(594,273)` で押したまま450 ms保持して撮影した。選択印は解放後に44 kHzへ移った。下矢印で48 kHz、マウスでOtherへ変更した。Cancelして開き直すとDevice Defaultに戻った。各状態の4地点で選択印の暗色画素数は両方式で一致し、入力と現在選択が対応した。表示の差は文字・円・選択印のアンチエイリアスに現れた。
- Reskia側のログに表の背景・列、ラジオボタンのCPUラスタ実行を記録した。画像と画素比較は `shortcuts.png`、`header-*.png`、`radio-*.png`、`control-pixels.json` を参照。今回のラジオ操作は取消しで終了し、音声設定を確定するケースは別の受入に引き継ぐ。
