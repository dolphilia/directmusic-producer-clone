# Project TreeのFinder貼り付けをlibfileclipboardへ移行

2026年12月6日。macOS 15.8.3（24H241、arm64）、英語UI、主窓1280 pt、2×。Finderで実ファイルを選択してコピーし、製品のProject Treeの行メニューと窓内の `Edit → Paste` を使った。試行ごとに `Meter Study.pro` を複製し、比較素材16件のSHA-256を照合した。 [段階1aの受入条件](../plans/macos-post-juce-integration-plan.md#31-ファイルクリップボード) · [比較素材](post-juce-preparation-2026-12-05.md#退役完了候補で使う比較素材)

## 製品操作の比較

| 実操作 | 退役完了候補 | Finder移行候補 |
| --- | --- | --- |
| 日本語名の `日本語 Segment.sgp` をFinderでコピーし、`Target` の右クリックから貼り付け | Paste無効。窓内Editでも無効 | Paste有効。元と同じバイト列で `Target` に追加し、`DenseStrips` 行を選択。保存と別起動で復元 |
| `.sgp` 2件と `Unsupported.txt` をFinderでコピーし、`Target` を選んで窓内の `Edit → Paste` | `Second Segment.sgp` を追加 | Finderの順で日本語名と英数字名の2件を追加。最終項目の `DockTarget` 行を選択。両ファイルは元と全バイト一致し、保存と別起動で復元 |
| `Unsupported.txt` のみをFinderでコピー | 行メニューと窓内EditでPaste無効 | 両方でPaste無効。入力Projectのハッシュは試行前と一致 |
| Finderで対象外のファイルをコピーしてから、Treeで `Meter Boundary.sgp` をコピーして貼り付け。Finderから日本語名をコピーし直す | アプリ内コピーを保存・復元。Finderでコピーし直すとPaste無効 | アプリ内コピーが先に入り、Finderでコピーし直すと日本語名だけが追加される。両項目を保存・別起動で復元 |
| Project直下に英数字名の1件を貼り付け | `DockTarget` 行を選択。元ファイルへの参照を保存・復元 | 同じ参照と選択を保存・復元。Project直下にコピーは生成されない |

旧実装はFinderから得たUTF-8のパスを、`juce::String(const char*)` のASCII変換を通していた。移行後はCライブラリが返したパスを `juce::String::fromUTF8` でコピーしてから結果を解放する。混在試行では、保存前の最終選択と保存したProjectの参照順を照合した。 [旧候補の記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-finder.cmyRMV65/baseline-mixed-reopen/>) · [移行候補の記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-finder.cmyRMV65/candidate-mixed/>)

## 要求の寿命とビルド

メインスレッドのC++アダプターは、同じコンテキストから形式と変更トークンを取得する。既存の拡張子と実ファイルの検査を使ってPasteの有効状態を決める。製品側では要求時のProject、Projectパス、貼り付け先とTree選択の世代、トークンを記録する。イベントループに戻った後で要求を一度だけ回収し、条件が変わった要求を破棄する。Projectの切替とアプリの終了は未回収の要求を取り消す。ファイルの実際の挿入には既存の `insertProjectPaths` を使う。

独立接続の8件は全件通過した。別の貼り付け先への切替、変更トークン、取消し、遅延完了の破棄と再試行は、名前付きペーストボードと読み取り待ちを模擬した接続試験で確認した。実FinderのmacOSバックエンドでは同じUIスレッドで読み取りが完了した。 [接続試験](../../apps/library-connection-tests/README.md) · [CTestログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-finder.cmyRMV65/connections-ctest.log>)

Producerの基点は `c51de81a4cf996d872fc3115bc3b7c44b9949aab`。作業ツリーの製品差分のSHA-256は `dd17f4d3f6e6fcfeca3dbd026245ec380d3c669bd801555fb7ad3dd6c2080ff5`。使用した `libfileclipboard` の31ファイルは `cbb2fa12be78a90756aecb93ad93a07c3f07675c` と一致し、ソース一式のSHA-256は `65c0453c81c52c91c3a7d3674af553de79d908e9b93a150374acec04ec63e51d`。CMake 4.5.1でDebug・Release・coreのみの構成を生成し、Releaseをビルドして全CTest 160件を通過した。リンクコマンドには `libfileclipboard.a` があり、`otool -L` の動的依存に同ライブラリは現れない。

署名済み展開候補の実行ファイルSHA-256は `63ab66a2a802a5c71bf02f22090ae6270b0c08e5120876414ff6eeb8d2a05766`。比較した退役完了候補は `7c2586f8cb58f0c31bf131dab0078eff665dd4045e9d3125f201969a58498610`。両候補の署名を検証した。Reskiaは同じ固定ビルドのUUID `206ADDF0-4987-3026-841F-0A45071C81B2` で、移行候補ではバンドル一式を再署名した。 [署名済みZIP・ソース・操作記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-finder.cmyRMV65/>)
