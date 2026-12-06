# デスクトップCライブラリの初期実装

2026年12月7日。macOS 15.8.3（24H241、arm64）で、`local/integration-libraries/` の作業用コピーを使って独立ライブラリを実装・検証した。 [計画と受入条件](../plans/desktop-c-platform-libraries-plan.md)

## 構成

| ライブラリ | 実装と使用した接続 |
| --- | --- |
| `libuisurface` | C17の保持バッファ、世代付き更新、論理矩形とピクセルの変換。macOSでは `libcocoa` の子ビュー、倍率通知、無効領域、RGBA8提示を使う。 |
| `libaccessibilitybridge` | C17のツリー検証・安定ID、操作配送、記録用バックエンド。macOSでは任意のAccessKit C 0.23.0を使い、デモの窓・描画・入力とアダプターのメインキュー配送を `libcocoa` 経由にした。 |
| `libcocoa` | Cヘッダー `raster_view.h` と `libcocoa_drawing_rgba8` を追加。NSViewの着脱、描画、倍率変更コールバックをライブラリ内のObjective-Cに置いた。画像タイルのコピーとCoreGraphicsによる提示はCで実装した。 |

新規2本の実装、デモ、テスト、インストール後の利用プロジェクトはCで構成した。両ライブラリのソースとCMake設定にApple SDKの直接参照や追加言語設定はない。共通コアは依存なしで構成でき、macOS版では `libcocoa` と、アクセシビリティ側ではAccessKitのインポート済みターゲットからリンク依存が伝播する。公式のAccessKit C 0.23.0はヘッダーとmacOS用静的アーカイブのSHA-256をCMakeで確認する。 [AccessKit C 0.23.0配布物](https://github.com/AccessKit/accesskit-c/releases/tag/0.23.0)

## 元リポジトリへの反映

| リポジトリ | 実装時の反映先 | コミット |
| --- | --- | --- |
| `libcocoa` | `codex/desktop-c-platform-libraries` | `5afc0bc2daed68620230f702a90c052d1b30e088` |
| `libuisurface` | `main` の初回コミット | `9ce594c36631040b8518854793d170f547976c78` |
| `libaccessibilitybridge` | `main` の初回コミット | `2684a555a235d532799ec56a1abff2ae8f34e4e7` |

新規2本の元リポジトリをコミットから展開し、作業用コピーと全ファイルの内容が一致することを確認した。コミットは元のローカルリポジトリにある。独立デモの固定版は上表の `libcocoa` を使用する。 [ソースの照合ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-c-platform-libraries-initial/logs/initial-repository-check.log>)

## 確認結果

- `libcocoa` のCTest 6件、新規2本のmacOS構成のCTest各2件、依存を無効にした共通コアの各1件を確認した。共通コアはASan／UBSanを有効にした。共通コアとmacOS版をそれぞれインストール先から別のパスへ移し、Cのみの利用プロジェクト4構成を構成・リンク・実行した。公開ヘッダーをC++20でも構文確認した。 [CTestログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-c-platform-libraries-initial/logs/>)
- `libuisurface` のメモリー描画先で1×／1.25×／2×、四隅と端のクリップ、ストライドとバッファ長、重複更新、乗算済み画素、旧世代の拒否を確認した。同一画面の実窓では1×で56 × 36 px（2,016画素）、2×で112 × 72 px（8,064画素）が変わり、周囲の画素は維持された。保持画素からの再表示と、リサイズで新しい寸法へ描き直した後の閉鎖を確認した。PNGの再表示比較ではディスプレイの色変換による微小な丸めを許容した。 [実窓の画面](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-c-platform-libraries-initial/surface/>) · [画素比較ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-c-platform-libraries-initial/logs/surface-pixels.log>)
- `libaccessibilitybridge` の記録用バックエンドで状態通知、メニューの開閉、削除後のID再利用拒否、遅延操作の拒否を確認した。外部AXクライアントから行メニューを開き、無効項目の `AXEnabled=false`、チェック付き項目の状態変更、子メニューの項目、Escごとのフォーカス復帰を照合した。メニューを閉じた後に、保持していた項目への操作でメニューが開かないことも確認した。 [外部AXログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-c-platform-libraries-initial/logs/ax-live.log>)
- VoiceOverを稼働させ、外部AXで開いた子メニューを字幕が認識し、Escで子→親メニュー項目→元の行に戻ることをAXフォーカスと字幕で確認した。VoiceOverのキー操作だけで無効項目へ移動する操作と子メニューを開く操作は未確認。VoiceOverと画面倍率は試験前の状態へ復元した。 [VoiceOverの字幕](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-c-platform-libraries-initial/voiceover/>) · [操作ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-c-platform-libraries-initial/logs/voiceover-live-ax-open.log>)

## 継続するmacOSの照合

デモの `Demo Project` 行で外部AXから操作名を列挙すると、`AXPick` と `AXPress` が返る。行の展開・折りたたみはデモの左右キーで、メニューはEnterまたは `Open Row Menu` の `AXPress` で操作できる。行に固有の開閉状態と `AXShowMenu`、VoiceOverのメニュー移動が必要な場合は、`libcocoa` のキャンバスAXに開閉とメニュー表示のCコールバックを追加し、無効項目・子メニューを含めて外部AXとVoiceOverで比較する。

次の製品受入では2本を同じ浮動Project Treeデモへ接続し、`libwindowhost` と組み合わせる。その後、Win32のバックエンドとProducerのTimeline・Project Treeで照合する。 [製品接続の順序](../plans/desktop-c-platform-libraries-plan.md#producerでの最初の受入)

## 元リポジトリのmainへの一本化

2026年12月7日。9本の作業用コピーに対応する元リポジトリを確認した。複数のブランチがあった2本は隔離したコピーで `main` を早送りし、macOS Releaseでライブラリとデモをビルドした。CTestはIMEの3件、UI部品の10件、移設したパッケージをCから利用する2件が成功した。 [ビルドと試験のログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/c-library-main-consolidation/>)

| リポジトリ | 統合後の `main` | ローカルとGitHubから削除したブランチ |
| --- | --- | --- |
| `libimebridge` | `6fbd757ac3411a045fdb24ceb6c62c36faf97f9a` | `codex/macos-libcocoa-adoption` |
| `libuicomponents` | `7a54286b13fd69010e02e709a8a6f508b03edf8b` | `codex/macos-libcocoa-adoption`、`codex/producer-post-juce-integration` |

GitHub側のブランチはGitHub Desktopから削除した。`libuicomponents` の既存worktreeは、作業ツリーがクリーンであることを確認し、同じコミットのdetached HEADに切り替えて残した。9本ともローカルとGitHubに `main` だけがあり、そのコミットが一致することを確認した。Producerで使用中の固定コミット7件と、削除した3ブランチの先端はすべて対応する `main` からたどれる。 [ブランチと固定コミットの照合ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/c-library-main-consolidation/final-refs.log>)
