# 浮動Project TreeとPropertiesをlibwindowhostへ接続

2026年12月6日。macOS 15.8.3（24H241、arm64）、英語1280 pt・2×。`Windows Focus Baseline.pro` を複製し、退役完了候補と同じ通常操作で比較した。 [段階2](../plans/macos-post-juce-integration-plan.md#41-windowhost-を製品で使える境界にする)

- Project Treeをドックから分離し、浮動行の `DenseStrips.sgp` からDeleteの確認窓を開いた。Cancelで同じ行が残り、両候補ともアクティブなSegment編集面へフォーカスが戻った。Projectと素材のハッシュは操作前後で一致した。
- 浮動Propertiesを表示したまま `DenseStrips → DockTarget → DenseStrips` と編集対象を切り替えた。Propertiesと主窓のタイトルが同じ対象へ追従し、Projectと素材のバイト列を保った。同じ署名済み候補で、浮動Synth Statusの親の最小化・復元、48 kHzの再生・Stop・Reset、別起動での配置も再試験した。 [実操作の記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-windowhost-attached.GkTjZPhy/>)

Project TreeはSynth Statusと同じボーダーレス窓の経路を使う。Propertiesは既存のタイトル付きAppKit窓、描画面、デリゲートを保ち、作業用 `libwindowhost` の `wh_macos_attach_child` で親に関連づけた。ライブラリ単体で既存子窓の表示、AppKitからの閉鎖、デリゲートの保持、閉鎖後の借用ハンドル失効を照合した。製品で確認したのは通常の確認窓の取消しと文書切替。異なる倍率の物理ディスプレイ間の移動と、第2バックエンドの受入は後続の比較とする。

Releaseの全CTest 160件、ライブラリの寿命・AppKit窓・パッケージ利用の3件が通過した。Producerの基点は `c51de81a4cf996d872fc3115bc3b7c44b9949aab`、製品差分のSHA-256は `4092499bb40f610879bc03b6afe0163470f7660585987dc629167cd6ca5df02f`。変更を含む `libwindowhost` のソース一式は `8dbb7ff58ab83af602d73770204a7508691cb1cefbb18d8dcb7da6a7a9c7b72c`。受入に使った署名済み展開実行ファイルは `c7dda72efc96dbf6427aabfb98c4c9603a88e0a30aaf707ce46a3c71dacff701`、ZIPは `c97177c6cacceae341c865080a69c7710765f9323918eb8f01720552e1b6820c`。 [署名済み候補・CTest・ソース](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-windowhost-attached.GkTjZPhy/>)
