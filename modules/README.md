# 製品ライブラリ

| モジュール | 責務 |
| --- | --- |
| [music](music/README.md) | 曲、時刻、音符、和声、Pattern |
| [engine](engine/README.md) | 再生プラン、Transport、音声・MIDI |
| [project](project/README.md) | 編集コマンド、履歴、保存、資産参照 |
| [formats](formats/README.md) | SMF・WAV・旧DirectMusic形式 |

4つの静的ライブラリを追加済み。現在は時間・音符、RIFF・JAZP・Sequence・PCM、文書履歴・Project、最小音源を実装している。和声・Style・残るMIDI・DSP等は[先行再構築計画](../docs/plans/directmusic-producer-macos-reconstruction-plan.md)に沿って拡充する。

公開ヘッダーは各モジュールの`include/producer/<module>/`、実装と内部ヘッダーは`src/`へ置く。依存方向の正本は[リポジトリ構成](../docs/architecture/repository-layout.md)。
