# ChordMapとTimelineのビューポート

標準のChordMapとTimelineを共用の可視範囲・クリップ部品に接続した。ChordMapのPath位置とPaletteの縦同期、Detailsからの復帰を既存の編集入口に渡す。Timelineの縦バーは固定ルーラーと下端Zoomを除くトラック領域を1ページとし、スクロール時も同じ範囲を入力とReskiaのつまみに渡す。比較構成はJUCEの `Viewport` を使う。[共用クリップ](../../apps/desktop/src/appearance/NativeOutlineViewport.cpp) · [ChordMap](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp)

署名済みarm64展開実行ファイルのSHA-256は `51624d8e95eae81b75191d1fb4402f249edf6d4e58965f9af5df5fedf66d176e`、ZIPは `62307592fd2ebc9884608792443647ca0cd3670f565ea43b15888bb7ad9e28a7`。標準160件と比較159件のCTestが通過した。標準の `Viewport` 直接生成は2から0翻訳単位へ減った。描画専用70オブジェクトのJUCEヘッダーは0件。静的リンク入力は `juce_graphics` が18、`juce_gui_basics` が5だった。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-timeline-chordmap-scroll-signed.aK5M5J/)

英語2×のChordMapで横矢印24 pt、ページ送り460 pt、つまみ637 pt、縦矢印33 pt、つまみ82 ptを記録した。狭い窓でも位置を保持し、Map DetailsからChord Pathへ復帰した。英語のSignpostのGroup、行とCadenceの追加、PathのEnd Signpost、コピー・貼り付け、保存とUndo／Redoを照合し、別起動で編集結果を確認した。日本語1×ではSignpost表の初回障害から復旧し、メニューを取り消して保存値を保った。[ChordMapの操作と保存](../../local/juce-retirement-dec01/appkit-timeline-chordmap-scroll-proof.wSqMN7/chord/)

`Vertical Integration.pro` で候補と先行 `1381630d…` の横・縦各2試行を実施した。全8試行でスクロール24回とズーム14回が画面に反映した。各試行で48 kHz、Waveの発音、1回のループと自然終了を確認した。外部コールバックの欠落、ルーティング欠落、期限超過は各0件。縦ズームのp95はこの候補の2試行で比較対象を上回った。計時作業と別候補のコンパイルを並行したため、最終候補の計時に引き継ぐ。[入力から画面反映までの計時と音声](../../local/juce-retirement-dec01/appkit-timeline-chordmap-scroll-proof.wSqMN7/timing/comparison.json)

| 操作 | 先行p95（ms） | 候補p95（ms） |
| --- | ---: | ---: |
| 横スクロール | 78.5–84.7 | 69.5–73.2 |
| 横ズーム | 78.1–84.5 | 76.9–81.2 |
| 縦スクロール | 44.6–82.7 | 50.6–52.4 |
| 縦ズーム | 66.8–87.8 | 89.1–91.6 |

候補265ファイルと試験資料1249ファイルをCT2000X8へ保管し、SHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-timeline-chordmap-scroll-2026-12-04.tsv)
