# Style Designerの一覧とMotifの追加描画

段階3で、Style Designerの背景、Pattern／Motifの一覧背景・見出し・選択行、範囲・フラグ、設定欄のラベルとChord RhythmをReskiaに接続した。Pattern／Motifの背景とMotifの赤い開始線も同じ切替を使う。編集の座標、選択、履歴と試聴は既存の処理を利用した。[Style DesignerとMotif](../../apps/desktop/src/editors/StyleEditor.cpp) · [既存のStyle Designer受入](reconstruction-gui-style-designer-2026-11-12.md)

通常とReskiaのarm64 Releaseをビルドし、CTestは各159件成功した。同じ署名済み候補を英語・1280 pt・Retina 2倍のAppKit窓で起動し、`Style Designer Study.pro` を方式ごとに複製した。実行ファイルSHA-256は `5f76551135188b4eadb4b8c552f5fe9ba48478e38f290f72cb9eba60b2cf7095`。入力 `Heartland Study.stp` は `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685`。候補、入力とソースのハッシュ、ドライバー、画像・AX・実行ログは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-style-designer.TYvUGh/` にある。

## 操作と保存

- Pattern Aを選び、右クリックメニューをEscで閉じた。Style Settingsで116.125 BPMを入力した状態を採取し、Escの後に112.000 BPMへ戻ることを照合した。
- Band一覧でDefaultを選び、Default Style Bandを有効にした。UndoでAlternateが既定に戻り、保存STPが入力と全バイト一致した。Redo後に既定BandがDefaultに戻り、選択直後に保存したSTPと全バイト一致した。
- Tempo欄から115.50 BPMを確定し、Save Fileで保存した。別起動のStyle Designerで115.50 BPM、Default、チェック状態が復元された。独立したRIFF検査でBandの順序とTempo以外の各チャンクを保持したことを確認した。両方式の保存STPは全バイト一致し、SHA-256は `2755ad84a3f9450639274bff3f88391338a31aea26a8a41328316cf9304c792b`。`verify.py` と `verified.json` に結果を保存した。

選択行の塗り8,000画素、設定の背景8,064画素、Motifの上部ルーラーから抜き出した10,640画素は両方式で一致した。共通ヘッダーのラベルと設定欄キャプションは文字の輪郭に差があった。Style Settings、Tempo、Band一覧と選択行のAX矩形は一致した。Reskiaの通常ログに背景・一覧・見出し・Chord Rhythm・ラベルとMotifのルーラー・開始線を確認した。比較領域は `pixels.json`、画像は `style-{juce,reskia}/{edit,reopened}/` にある。

## 試聴

別起動でaccordion Motifを開いて通常のPlay From Startを実行した。両方式のCore Audio callbackは48 kHz、試聴サンプル61,031フレーム、ピーク0.024200761690736、2.0779167秒の自然終了で一致し、ルーティング欠落は0だった。残響末尾を待ち、再生フラグが解除された状態を `playback-settled.json` に保存した。Reskiaの初回採取は自然終了後も残響の再生フラグが立っている時点だったため、同じ保存STPで別起動して静止まで採取した。今回の試聴はMotif単体の実機回帰として記録した。

範囲・フラグ、Chord Rhythmセルの追加状態、StyleとMotifの追加操作、日本語・狭幅、入力文字と画面への最終出力は台帳に記録した。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
