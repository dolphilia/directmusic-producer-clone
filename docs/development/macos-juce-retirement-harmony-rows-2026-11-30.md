# 横TimelineのChordMap・Chord・Signpost本体を直接描画

2026-11-30。英語1280 pt・Retina 2×。先行展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` と、試作のarm64実行ファイル `7e1122d750f0bb240772bb0be2700947e956e3cfa774e31d6e44f7d0144242ba` を比較した。試作はアドホック署名済みZIP `fb2434f40623b8ced49d2c77b340bd2d08df8fecf256686307bd63b9c23aa5cc` を空の場所に展開し署名を検証した。 `S4 Integration.pro`（`9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a`）、`Embedded.sgp`（`c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655`）、UI設定（`a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`）を候補別に複製した。[既存の一連の試験](macos-reskia-timeline-harmony-tracks-2026-11-29.md)

両候補でAppKit窓とReskiaの外枠・エディター・部品を有効にし、試作では `PRODUCER_NATIVE_SEQUENCE=1`、`PRODUCER_NATIVE_HARMONY_ROWS=1` と先行のBands・Grooves・CC・Mute・Tempo・TimeSig・Marker・Lyricの専用行を有効にした。両候補に音声デバイスを切り離す診断条件を適用した。専用NSViewが3行の背景・拍線、網掛け、文字、選択、ChordとSignpostの継承ラベルを描く。見出し・Compose Chordsボタンと参照メニューの入口は既存ホストが提示する。[画面の実装](../../apps/desktop/src/editors/Timeline.cpp) · [音声デバイスの診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

1. TreeでEmbeddedを開き、ChordMap行 `(325,197)` ptからF11で `S4 Integration: Chordmap1 Major` の参照一覧を開いた。Escで閉じると既存の参照を保持し、別起動で同じ値を表示した。
2. Signpost行 `(419,222)` ptでGroup FのCadenceを解除した。Undoでチェックを復元し、Redo後に別起動で解除状態を確認した。Chord行 `(324,246)` ptからChord名MをMAへ変更しReturnで保存した。
3. 同じ操作列でGroove Level 80→78とBand名 `Harmony Signal Alt` を確定した。BandのUndo／Redoを行い、別起動で両項目を表示した。保存SGPは両方 `fafe52fbca5eac19e7a7e1274892c0b05f6378a2ce3bcb4d827b9cd2a697537e`。独立RIFF確認で `sgnp`、`crdb`、`cmnd`、`UNAM` だけが変わり、他の文書は入力と全バイト一致した。
4. 網掛け範囲29,400画素は両候補で一致。編集時の選択とラベルを含む範囲では、ChordMap 59,690画素中702、Chord 37,400画素中877、Signpost 37,400画素中145にRGB差を記録した。専用PNGは `5e7d36c9f314d34b0fff44aba6896d101c36641a7cc6236e5205ef84ee95c178`。試作の39更新で描画p95は3.552 ms、提示p95は1.321 ms。最初の全面と通常操作の最大1077×657 ptを含む。入力から可視更新までと実機再生中の時間は引き継ぐ。

試作のReleaseで全160 CTest成功。0〜6,144 tickの範囲WAVは両候補の編集前後で全バイト一致した。48 kHz・ステレオ192,000フレーム、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-harmony-rows-verified/` と `harmony-row-tests/`。同じ候補でのCore Audio実機、組み込みPatternのないChord行、和声行の欠落参照・複数グループ、継承ラベルの水平スクロールは再試験する。
