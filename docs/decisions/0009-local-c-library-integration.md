# 0009 自作Cライブラリを作業用コピーで統合する

2026年12月6日。JUCE描画退役後の統合では、自作6ライブラリをProducerの `local/integration-libraries/` にコピーし、ソースからビルドした静的ターゲットを使う。機能の不足がわかった時点でコピーを直接編集し、ライブラリとProducerの呼び出し元を同時に試験できるようにする。 [対象と初期コミット](../plans/macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業)

作業用コピーはProducerのGit対象外とし、受入時のソースを外部ディスクに記録する。統合完了後、受入済みの差分を元リポジトリの `main` に統合してGitHubへ反映する。不要になった統合済みの作業ブランチはローカルとGitHubから削除する。`main` に含まれる確定コミットから静的ライブラリを再ビルドし、Producerとの組み合わせを再検証する。 [統合とブランチ整理](../plans/desktop-c-platform-libraries-plan.md#元リポジトリのmainへ統合する手順)

段階5の統合候補では、変更した `libwindowhost` と `libuicomponents` を各元リポジトリの専用ブランチにコミットした。残る4件は初期コミットを確定版にした。標準構成は、CMakeが隣接Gitリポジトリから必要な確定コミットを `git archive` でビルド先へ展開し、同じ静的ターゲットを使う。Gitリポジトリの親を変更する場合は `PRODUCER_C_LIBRARY_REPOSITORIES_DIR`、展開済みの作業用コピーを使う場合は `PRODUCER_LOCAL_LIBRARIES_DIR` を指定する。 [確定コミットとアーカイブ](../development/post-juce-integration-release-2026-12-06.md#バイナリ監査とソース) · [CMakeの既定設定](../../cmake/ProducerLocalLibraries.cmake)
