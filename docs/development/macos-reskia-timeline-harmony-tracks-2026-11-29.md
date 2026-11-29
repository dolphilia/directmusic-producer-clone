# 横TimelineのBand・ChordMap・Chord・Signpost・Command

Band行の背景・拍線・名前と選択面、ChordMapの網掛けと参照、Chord・Signpost・CommandのイベントをReskiaに接続した。時刻イベント行で共通のヘッダー、選択背景と拍線、ルーラーボタンのアイコンとトラック選択ボタンにも同じ切替を適用した。色・座標と入力の経路は従来のものを使った。[横Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp) · [S4の既存受入](reconstruction-gui-s4-2026-11-12.md)

通常構成とReskia構成でarm64 Releaseをビルドし、CTestは各159件成功した。署名済み候補の実行ファイルSHA-256は `44606a48e81b28145e0b723b62d6b265557a495e33e0913147e02f777fe97ca5`。同じ候補を英語・1280 pt・Retina 2倍のAppKit窓で使い、S4 Integrationの保存済み入力を両方式に複製した。候補・入力とソースのハッシュ、操作と画像・AX、実行ログと保存ファイルは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-timeline-harmony-tracks.TcnhnG/` にある。

| 画面 | 実機で照合した操作 |
| --- | --- |
| ChordMap | Embeddedの参照を選び、Chordmap1 Majorの候補一覧を開いてEscで閉じた。再表示と別起動で同じ参照を保持した。 |
| Signpost | Group FのCadenceを解除し、Undoで復帰、Redo後に別起動して解除状態を復元した。 |
| Chord | 先頭のChord名をMからMAへ変更した。初回はTabで欄を離れると変更が保存されなかったため、両方式でReturn確定を使って再試験した。別起動でもMAを表示した。 |
| Command | Groove Level 80を78へ編集し、別起動で復元した。 |
| Band | Harmony SignalにAltを付けた名前を入力し、Undoで復帰、Redo後に別起動して反映された名前を確認した。 |

両方式の `Embedded.sgp` は全バイト一致した。SHA-256は `fafe52fbca5eac19e7a7e1274892c0b05f6378a2ce3bcb4d827b9cd2a697537e`。独立したRIFF比較で `sgnp`、`crdb`、`cmnd` とBand名の `UNAM` のみが変わり、参照先と他の文書を保持したことを確認した。結果は `verified.json`。

Reskiaの通常ログで各イベントと帯、共通ヘッダーとボタンを確認した。比較範囲ではトラック選択ボタン528画素が一致し、ChordMap網掛け、Chord・Command・Signpostの選択面は最大3の色チャンネル差だった。Band名とルーラーアイコンには輪郭の差があった。結果と範囲は `pixels.json`。

別起動後の通常演奏で、48 kHzのCore Audioは両方式でDLS 40,640フレーム、ピーク0.1400075、停止後0。外部コールバックとルーティングの欠落は0件だった。別プロセスの診断で保存後の0〜6,144 tickを書き出した48 kHz・16-bitステレオ192,000フレームのWAVは全バイト一致し、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。PatternとWaveの既存受入、他の時刻イベント、複数グループとポップアップの最終合成は台帳で引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
