# project

文書の編集コマンド、Undo／Redo、dirty、資産参照、保存・復元を所有する。`music`、`formats`、非実時間の保存用ライブラリへ依存し、再生エンジンへは依存しない。

ターゲットは`producer_project`。`Document`がRIFFと保存checkpoint・履歴を所有し、`Session`がJAZP Projectと文書の所有・参照・保存を管理する。Windows区切りの相対パスはview上で解決し、原本の文字列を推測で置換しない。

旧[Framework](../../legacy/windows/src/producer/framework.cpp)と[文書モデル](../../legacy/windows/src/producer/document.h)の規則を参考にする。現在の先行再構築ではProducer文書sessionがRIFFと既知field・編集モデルの対応を所有し、未知データを保持する。Windows型やCOMを公開APIへ出さない。詳細は[先行再構築計画](../../docs/plans/directmusic-producer-macos-reconstruction-plan.md)を参照する。
