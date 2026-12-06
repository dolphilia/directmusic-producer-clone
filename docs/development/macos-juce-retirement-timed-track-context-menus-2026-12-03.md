# Timeline時刻行のセルメニュー

Tempo・拍子・歌詞で共有するセルメニューと、Groove・Signpost・ChordMapで共有するセルメニューをReskiaに接続した。横・縦Timelineの呼び出し先、座標と操作は既存の処理を使う。[実装](../../apps/desktop/src/editors/Timeline.cpp)

署名済み展開アプリのarm64実行ファイルのSHA-256は `8b0b91a0b050a3ac8f65bac7ab6fb882e55c0e1794e0e5e96882856096f64d89`。ZIPは `7b8a2ad6a830372d55c642b793a0f6519c4a46b73c989b6d237d85a4560ef779`。標準160件と比較159件のCTestが通過し、保管先の署名とファイルを照合した。[保管台帳](../../local/external-storage/juce-retirement-timed-track-context-menus-2026-12-03.tsv)

横Timelineで右クリック→Esc→再表示→Propertiesを操作した。日英で `Embedded.sgp` のGroove Level 80、`Tempo Boundary.sgp` の96.50 BPMと第4小節の拍子を表示した。英語2×で診断PNG、日本語1×でTempoメニューの初回失敗と再表示を確認した。Project一式を変更せずに3件とも元の入力へ戻れた。歌詞・Signpost・ChordMapと縦Timelineでの呼び出しを共用経路の追加照合として引き継ぐ。
