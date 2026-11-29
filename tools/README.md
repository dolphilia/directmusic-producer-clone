# 開発補助ツール

fixture生成、音声解析、保守作業等の実行可能な処理を置く。複数言語があっても最初は用途で整理し、実行引数と入出力を明示する。

| ツール | 用途 |
| --- | --- |
| [setup-macos.sh](setup-macos.sh) | Apple Silicon Macで固定JUCEを取得し、新しいディレクトリでDebugまたはReleaseを構成・ビルドしてCTestを実行する。 |
| [original-runtime-macos.sh](original-runtime-macos.sh) | DirectMusic Producer原版のCrossOverボトル・UTM VM・導入素材を退避、SHA-256照合、復元する。 |
| [Win32 Control Reference](win32-ui-reference/README.md) | Windowsの標準コントロールを実機の描画で比較するための見本と、UTMに挿入するISOを作る。 |

引数と導入順は[macOSクリーンインストール後の開発再開](../docs/development/macos-clean-install.md)を参照する。旧ツールは[legacy/windows/scripts](../legacy/windows/scripts)に保管している。
