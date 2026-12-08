# libcocoaの上流更新と固定版の再検証

2026年12月8日。GitHubの `main` と隣接するローカルリポジトリの `main` が一致することを確認し、`libcocoa` の固定コミットを `2d02fe0c78bd881b0e81a8b42f4c78439860a56d` から `6f229f193ce210305aae84a8b4a20c671d7b591d` に更新した。同じコミットから `local/integration-libraries/libcocoa/` を展開し、233ファイルの内容と実行ビットを照合した。窓、スクロール、分割ビュー、フォーム、入力などにC APIが増えた。arm64の静的ライブラリで `libcocoa_` で始まる公開シンボルは194から553になり、更新前の194件はすべて存在する。 [固定コミット](../../cmake/ProducerLocalLibraries.cmake) · [ブランチと作業用コピーの照合](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/desktop-libcocoa-refresh.sCuobI/refs-and-copy.log>)

## 他のCライブラリ

9本すべてで、今回確認した時点のGitHubとローカルの `main` が同じコミットを指し、`main` が唯一のブランチだった。Producerが固定するコミットは各 `main` からたどれ、各作業用コピーのファイルは固定版に一致した。他の8本の固定コミットは引き続き使用する。

| ライブラリ | 固定版に対する上流の差分 |
| --- | --- |
| `libimebridge`、`libuicomponents` | 同じコミット |
| `libatomicwrite`、`libfiledialogbridge`、`libwindowhost`、`libuisurface`、`libaccessibilitybridge` | `.gitignore` の `.DS_Store` 設定 |
| `libfileclipboard` | `.gitignore` と、同一インストール先にある `libcocoa` を使うパッケージ試験。上流 `a8b9573` と今回の `libcocoa` で、単体・macOS・パッケージの3件が通過 |

## macOSでの検証

- 固定版から構成した `libcocoa` のCTest 48件、`libuisurface` と `libaccessibilitybridge` の各2件が通過した。3本をインストール後に別のパスへ移設し、Cのみの利用プロジェクトから構成・リンク・実行した。ネイティブキャンバスとAccessKitの両方で、同じCの窓への接続、画素の読み戻し、無効な操作の拒否、リサイズと切断を確認した。 [単体・移設パッケージ試験のログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/desktop-libcocoa-refresh.sCuobI/package-consumer/verify.log>)
- 固定版を使ったmacOS独立接続CTest 17件が通過した。ネイティブキャンバスとAccessKitの両経路で、浮動パネルの開閉、描画、フォーカス復帰を確認した。 [独立接続CTest](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/desktop-libcocoa-refresh.sCuobI/connection-ctest.log>)
- Producer `47768fa4` のソースに新しい固定版を適用し、`macos-release` でクリーンビルドした。CTest 166件が通過した。Releaseを起動して試験用の `Windows Focus Baseline.pro` を開き、終了コード0とProject一式のバイト一致を確認した。 [製品CTest](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/desktop-libcocoa-refresh.sCuobI/producer-ctest.log>) · [製品の起動試験](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/desktop-libcocoa-refresh.sCuobI/producer-smoke.log>)
