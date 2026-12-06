# スクロールバー修正後に共有方式のTimelineを再計時

2026-12-05。EV2785の2×表示で、作業領域の背面・主窓状態・スクロールバーの描画順の変更を含む候補 `b978ed16…` を先行 `571585d0…` と比較した。ビルドを止め、`Vertical Integration.pro` の同一素材と操作列で、共有方式の横・縦を各候補2回ずつ測った。試験側の素材は操作前後で一致した。[候補、8試行と比較結果](../../local/juce-retirement-dec01/appkit-native-current-shared-timing.T4ImUA/) · [スクロールバーの修正](macos-juce-retirement-native-sequence-scrollbar-overlay-2026-12-05.md)

| 入力から画面反映までのp95 | 先行（ms） | 修正候補（ms） |
| --- | ---: | ---: |
| 横スクロール | 43.996〜48.625 | 43.400〜50.727 |
| 横ズーム | 46.251〜59.024 | 53.927〜56.169 |
| 縦スクロール | 41.278〜44.501 | 41.040〜42.202 |
| 縦ズーム | 51.283〜51.617 | 36.287〜37.695 |

各試行でスクロール24回とズーム14回が画面に反映した。48 kHzの再生で外部コールバック欠落、音声期限超過、ルーティング欠落は各0件。横の操作には試行間の差が残る。配布判定では、リンク変更後の同一展開候補で共有・独立方式を再計時する。[入力・画面反映・音声](../../local/juce-retirement-dec01/appkit-native-current-shared-timing.T4ImUA/comparison.json) · [更新領域と描画・提示](../../local/juce-retirement-dec01/appkit-native-current-shared-timing.T4ImUA/display-stages-summary.json) · [AppKit入力](../../local/juce-retirement-dec01/appkit-native-current-shared-timing.T4ImUA/appkit-input-summary.json)

967件の計時資料をCT2000X8へ保管し、ハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-shared-timeline-scrollbar-timing-2026-12-05.tsv)
