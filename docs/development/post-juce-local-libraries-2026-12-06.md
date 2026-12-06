# 自作Cライブラリの作業用コピーと静的リンクの検証

2026年12月6日。退役後の統合で使う自作6ライブラリを、隣接リポジトリの指定コミットから `local/integration-libraries/` に展開した。全164ファイルの内容を元のGitオブジェクトと照合した。コピーに `.git` はなく、Producerでは既存の `/local/` の除外が適用され、追跡ファイルは0件。 [初期コミットとターゲット一覧](../plans/macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業)

## macOSでの独立接続

| 対象 | コピーからリンクした静的ライブラリ | Release CTest |
| --- | --- | --- |
| `apps/library-connection-tests` | `atomicwrite`、`fileclipboard`、`filedialogbridge`、`imebridge`、`windowhost` | 8/8 |
| `apps/retained-ui-prototype` | `windowhost`、`uicomponents_core`、`uicomponents_widgets`、`uicomponents_classic` | 6/6 |

ビルド出力と2つの実行ファイルのリンクコマンドで `.a` の使用を確認し、`otool -L` で対象6ライブラリの動的依存がないことを確認した。保持型UI試作のReskiaは既存の固定dylibを使った。ビルド先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/build/post-juce-local-libraries-2026-12-06/`。今回の検証範囲は独立プロジェクトのReleaseの構成、ビルド、CTest。製品側の接続と、コピーに加えた変更の元リポジトリへの反映は計画の後続段階で行う。 [接続試験の再現手順](../../apps/library-connection-tests/README.md) · [保持型UI試作の再現手順](../../apps/retained-ui-prototype/README.md)

## 初期版の復元

`/Volumes/CT2000X8/directmusic-producer-clone/archive/post-juce-local-libraries-2026-12-06/` に初期ソース、両CTestログ、両リンクコマンドと `SHA256SUMS` を保管した。`source-baseline.tar` のSHA-256は `ecfdea86f7d384547dbb2bbf95c38e46bbb4d4cc2c8671ffb26b95068effa6eb`。展開した内容を作業用コピーと全ファイル照合した。復元時はアーカイブディレクトリで `shasum -a 256 -c SHA256SUMS` を実行し、新しい作業環境の空の `local/` へ `source-baseline.tar` を展開する。
