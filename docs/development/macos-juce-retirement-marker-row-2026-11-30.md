# 横TimelineのMarkerとLyricを直接描画

2026-11-30。英語1280 pt・Retina 2×。`Event Track Study.pro`（`e5eb03951d7a2baecbb377bc9dcd2d1ee485c5fa4e317af46b0dfb3ce02b7cd3`）、`Segment1.sgp`（`6be868fcc3c47b09cbd5cf2e9126fac141cd5e86db2bf8585f980259d6d44e72`）、UI設定（`a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`）を候補ごとに複製した。先行展開実行ファイル `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`、Markerの試作 `77fc14b9b564c120007140a690f006f6a2fb1d72ae82bfb1848b20210da52a1d`、罫線修正とLyricを含む展開候補 `493cd290625395976bdf6750366754e8d86047dfb31d61fff7f158e8864aa271`。後継候補のアドホック署名済みZIPは `06b0ebb37ee731cde5fd1f1a5f3086cdc3691bf4eecda6c0eced4a618dce10dc`。空の場所に展開して署名を検証した。AppKit窓・Reskia部品を両方で有効にし、試作で `PRODUCER_NATIVE_SEQUENCE=1`、`PRODUCER_NATIVE_MARKER=1`、後継候補に `PRODUCER_NATIVE_LYRIC_ROW=1` と `PRODUCER_NATIVE_LYRIC_TEXT=1` を加えた。音声デバイスを切り離す診断条件で比較した。[診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

## Markerの上下段

拍線・Grid・位置線と、上段のMarkerと下段のEnter Switch Pointの矩形を専用NSViewへ提示した。選択中の色と時刻の幾何を既存編集コマンドから得る。`Segment1.sgp` をTreeから開き、同じ拍の上段 `(450, 600)` ptと下段 `(450, 608)` ptをクリックしてF11を押した。両候補で第2小節第2拍第3 Grid。上段のDecrease Gridを1回押して第2 Gridに変更した。保存、Undo／Redo、別起動で上段 `(444, 600)` ptから第2 Gridを確認し、下段の第3 Gridを保持した。両候補の保存SHA-256は `496fbb28b26f07b7f05bfc36a17e0f20c30af585cfb4e430c20bf30799bd1f49`。独立RIFF読み取りで `play` のみ4224→4032 tickへ移り、`vals` は4224 tickのまま。UndoのSGPは入力と全バイト一致した。[上下段の従来試験](reconstruction-gui-marker-mute-2026-11-12.md) · [Markerの描画](../../apps/desktop/src/editors/Timeline.cpp)

初期候補で最後の行の下端に1814 px幅の2画素行の差を確認し、専用描画に罫線の厚さを渡した。後継候補では基準、上段／下段の選択、編集確定、別起動の各76,860画素が全画素一致した。0〜11,520 tickの範囲WAVは初期候補と先行候補の編集前後4本とも48 kHz・stereo・360,000フレーム、SHA-256 `01ccd743427bf7e2bf9cafe719ace6b4da13c8ee98889d132abd32839b152fb9`。実機でのPlay MarkerからEnter Switch Pointへの遷移は再試験対象。

## Lyric行と本文の連動

Lyric行の歌詞、同じ拍に複数あるときの斜体、文字幅に応じた選択背景、拍境界を専用ビューで描いた。本文欄とCycle Lyricsは既存のコマンドと同じデータを参照する。横Timelineの同じ76,860画素の範囲で新しいLyric行のRGB差は1,055画素。専用PNG `89510b713819d2b980ebfe7423257db132803cdeaa85fdac052be8136a7c6f2d` を採取した。本文の空欄・Esc・Cycle・英語確定とUndo／Redo・別起動を再試験し、`Lyric B Revised` のSGPは `be6fdae4fc7fb017589a66ea0565ec6931ba80648d4397cb05a16740e9559b59`。日本語の候補・Esc・Tabでの確定、Undo／Redo・別起動を同じ候補で行い、SGPは `4c7de2f73d3340ddd0536fb5a10e2c3dfa2e1ba21d469944a96ca93d979d9461`。同じ候補でHelpの英語索引／検索とTreeの日本語改名・別起動を再実行した。[Lyric本文の入力と再生の記録](macos-juce-retirement-lyric-input-2026-11-30.md)

Reskia有効Releaseの全160 CTestが成功した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-marker-row/`、`native-lyric-marker-rules/`、`marker-lane-tests/`、`lyric-native-tests/candidate-row*/`、`help-query-tests/latest-shared-en-direct/`、`tree-rename-tests/latest-shared-direct/`。通常の実機Core Audioで確認する範囲はMarkerの遷移とLyricの通知時刻3841 tick。
