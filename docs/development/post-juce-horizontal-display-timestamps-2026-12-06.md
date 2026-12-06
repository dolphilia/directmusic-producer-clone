# 横Timelineの表示時刻をWindowServerの記録で照合

2026年12月6日。macOS 15.8.3（24H241、arm64）の外部ディスプレイ1台を2×に設定し、`Vertical Integration.pro` の作業コピーを各1280 ptの主窓で再生した。退役完了版 `7c2586f8…` と統合候補 `8e640b81…` は署名と実行ファイルのハッシュを照合した。実行順は退役完了版、統合候補、統合候補、退役完了版。 [配布候補の統合受入](post-juce-final-acceptance-2026-12-06.md) · [試行・コード・集計](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-display-timestamps.kGEhrkjk/>)

試験が送ったCGEvent、AppKitのスクロール受信とズームボタン解放、全体更新要求、描画の開始・提示、画面の変化を同じ時間基準で記録した。画面のサンプラーはScreenCaptureKitの完了フレームから `displayTime` を取得し、収録コールバックの受信時刻も記録した。全体更新が提示された後に3,000以上のサンプル点が変化したフレームを対応づけた。4試行ともスクロール24入力、ズーム14入力が対応した。 [WindowServer表示時刻の定義](https://developer.apple.com/documentation/screencapturekit/scstreamframeinfo/displaytime) · [集計JSON](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-display-timestamps.kGEhrkjk/comparison.json>)

| 順番と候補 | スクロールの表示p95 | ズームの表示p95 | スクロールの描画開始→提示p95 | スクロールの提示→表示p95 |
| --- | ---: | ---: | ---: | ---: |
| 1. 退役完了版 | 44.545 ms | 120.612 ms | 6.201 ms | 23.420 ms |
| 2. 統合候補 | 51.171 ms | 119.063 ms | 6.209 ms | 33.666 ms |
| 3. 統合候補 | 47.198 ms | 118.085 ms | 6.095 ms | 28.622 ms |
| 4. 退役完了版 | 45.808 ms | 124.870 ms | 5.401 ms | 30.992 ms |

入力からWindowServer表示までのスクロールp95は、隣接試行の比較で統合候補が約1.4〜6.6 ms長かった。中央値は退役完了版が32.584〜37.870 ms、統合候補が36.108〜36.213 msだった。スクロールの全体更新要求から描画開始までのp95は退役完了版が14.954〜17.521 ms、統合候補が15.147〜15.917 ms。表示から収録コールバックまでのp95は対応フレームで0.408〜1.357 msだった。提示から表示までの差は試行の順序で入れ替わった。比較から製品内の特定の処理に起因する遅延は確認できなかった。

4試行とも48 kHzで1回ループして自然終了し、非ゼロ出力1,117,907フレームとWave 24,000フレーム、外部コールバック・経路の欠落と締切超過0件を確認した。試験前後の入力ファイルのSHA-256が一致した。計測は外部画面1台の環境で実施した。 [改定後の受入範囲](../plans/macos-post-juce-integration-plan.md#6-変更単位と統合受入) · [計測時の機器条件](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-display-timestamps.kGEhrkjk/physical-inventory.log>)
