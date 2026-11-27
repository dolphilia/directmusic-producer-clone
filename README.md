# DirectMusic Producer macOS reconstruction

DirectMusic Producerの解析・再構築で得た知見とC++資産をもとに、macOSで使える音楽オーサリングツールを作るプロジェクトです。まず原版にできるだけ近い画面・操作・文書・音楽機能を持つMac版を再構築し、その後に現代の制作環境としてブラッシュアップします。

採用スタックは**C++20＋JUCE 9＋CMake**。macOSではCore Audio／Core MIDIを利用します。原版をMac上で実行する方式ではなく、資料と再構築ソースを参考に動作するアプリを作ります。

## 現在の状態

2026-11-10、新しい開発構成への配置変更を実施しました。旧Windows環境を`legacy/windows/`へ移し、新製品の置き場所とCMakeの入口を用意しています。

固定版JUCE 9.0.5でMacアプリを構築し、Projectの保存・別プロセスでの復元、Sequence／CC／Tempo／拍子の編集、Transport、SMFの取り込みと書き出し、Core MIDIの送受信と録音を接続しました。Bandの鍵盤範囲・移調は、Segment再生と入力モニターのDLS音色に反映されます。DLSのRegion・PCM・ループ編集、Waveのステレオ編集・試聴、WaveとDLS間のPCM切り取り・貼り付けと文書の相互変換、波形の拡大・ゼロ交差・ループ終端探索と複製、Timeline上の複数配置の一括編集・Part管理、Wave Variationの自動選択・手動切替・Pattern同期、イベントごとの音量・ピッチ幅と無効化フラグ、取消し可能なバックグラウンド音声書き出しにも対応します。Secondaryの独立再生と、境界でのPrimary切替に対応しました。Debug／ReleaseのCTestは各119件、core ASan／UBSanは118件成功しました。DLSとWaveを含むProjectの保存・再読込とCore Audio callback上の発音を確認しています。実音の録音照合と計画全体の受入は継続中です。[SecondaryとTransitionの実装記録](docs/development/reconstruction-r3-secondary-transition-2026-11-11.md)、[Waveループ編集の実装記録](docs/development/reconstruction-r4-wave-loop-tools-2026-11-11.md)を参照してください。

Style／Pattern／Motif の編集、Pattern のピアノロールと Variation 選択表、共有 Part の独立化、Style／Motif 所有 Band の編集と、Project の保存・再読込に対応しました。Segment の Chord Track を編集すると Pattern／Motif の試聴に和声が反映されます。Chord／Scale は鍵盤で編集できます。ChordMap の節点・接続と Segment の SignPost からコード進行を生成できます。StylePlayer は複数の Pattern と Motif を通常の Segment に生成し、seed と設定を保存します。Timeline の Groove ストリップで Command を編集し、StylePlayer の生成に反映できます。Marker と Lyric を Timeline で編集でき、Play Marker を境界とする切替と再生位置に応じた歌詞表示を確認しました。Mute Track の拍単位の消音と PChannel 再割当は、再生と WAV 書き出しに反映されます。Param Track のカーブで組み込み Velocity Tool を制御し、音符のベロシティと DLS Region を変えられます。SegmentRef から別の Segment と Style Motif を指定位置で重ねて再生し、Primary を参照先に切り替えられます。Control Secondary の Tempo と Mute Track を同時再生中の Segment に適用し、Chord Track の変更を Motif の相対音符に反映できます。Segment の Style ストリップに Style を配置すると、Pattern の境界で Command による Groove と Fill の変更が反映されます。専用の Time Signature Track がない場合は Control Secondary の拍子で演奏位置と起動境界を判定します。Secondary、Transition、Pattern／Motif 試聴で Next Grid を選べます。[Style 文書の実装記録](docs/development/reconstruction-r5-style-documents-2026-11-11.md)・[Pattern 編集の実装記録](docs/development/reconstruction-r5-pattern-roll-2026-11-11.md)・[Chord 鍵盤と S4 の受入記録](docs/development/reconstruction-r5-chord-keyboard-2026-11-11.md)・[Command Track の実装記録](docs/development/reconstruction-r6-command-2026-11-11.md)・[MarkerとLyricの実装記録](docs/development/reconstruction-r6-cues-2026-11-11.md)・[Mute Trackの実装記録](docs/development/reconstruction-r6-mute-2026-11-11.md)・[Param Trackの実装記録](docs/development/reconstruction-r6-param-2026-11-11.md)・[SegmentRefの実装記録](docs/development/reconstruction-r6-segment-ref-2026-11-11.md)・[Primary切替の実装記録](docs/development/reconstruction-r6-primary-ref-2026-11-11.md)・[共有テンポの実装記録](docs/development/reconstruction-r6-control-ref-2026-11-11.md)・[共有Muteの実装記録](docs/development/reconstruction-r6-shared-mute-2026-11-11.md)・[共有Chordの実装記録](docs/development/reconstruction-r6-shared-chord-2026-11-11.md)・[Style Trackと共有Commandの実装記録](docs/development/reconstruction-r6-shared-command-2026-11-11.md)・[共有拍子の実装記録](docs/development/reconstruction-r6-shared-meter-2026-11-11.md)

AudioPath を作成し、PChannel のルート、バッファ音量、パン、Send、効果順を編集できます。Primary に埋め込んだ設定は再生と WAV 書き出しに反映されます。Waves Reverb と Environmental Reverb は macOS の内蔵 DSP で処理します。[AudioPath の実装記録](docs/development/reconstruction-r6-audiopath-2026-11-11.md)

Container では文書の参照と埋め込みを編集し、alias から Segment を試聴できます。ToolGraph の組み込み Velocity Tool は PChannel と処理順に従ってベロシティを変え、再生と WAV 書き出しに反映します。[Container と ToolGraph の実装記録](docs/development/reconstruction-r6-container-toolgraph-2026-11-11.md)

Script の Source、ルーチン、実行時の変数を編集・確認できます。対応する VBScript では Container の alias から Primary と Secondary を起動し、インスタンスごとに停止できます。[Script の実装記録](docs/development/reconstruction-r6-script-2026-11-11.md)

Segment の Timeline に Script Track を追加すると、ルーチンを時刻に割り当てて再生時に呼び出せます。物理時刻と論理時刻、Prepare／Queue／At Time を Project に保存します。WAV 書き出しは対応する Play／Stop とその前のルーチンを再現します。[Script Track の実装記録](docs/development/reconstruction-r6-script-track-2026-11-11.md)

## 開発の入口

- [文書索引](docs/README.md)
- [現在の計画 — Windows追加調査をmacOS版に反映する（9ceedcdd）](docs/plans/macos-windows-gui-followup-9ceedcdd-plan.md)
- [先行再構築計画・段階ごとの受入条件](docs/plans/directmusic-producer-macos-reconstruction-plan.md)
- [後続の近代化計画](docs/plans/macos-development-plan.md)
- [リポジトリ構成と依存方向](docs/architecture/repository-layout.md)
- [技術スタックの採用](docs/decisions/0001-technology-stack.md)
- [開発環境・ビルド](docs/development/building.md)
- [macOS初期化後の開発・CrossOver・UTM復旧](docs/development/macos-clean-install.md)
- [Mac配布候補・利用手順・S1〜S6の対応](docs/development/reconstruction-r7-distribution-2026-11-12.md)
- [実装・検証記録](docs/development/reconstruction-progress-2026-11-10.md)
- [配置変更の記録](docs/development/repository-layout-migration-2026-11-10.md)
- [構成提案と採用理由](docs/proposals/repository-structure-proposal-2026-11-10.md)

macOSのリポジトリルートで実行します。取得手順・起動方法・確認範囲は[開発環境](docs/development/building.md)を参照してください。

```sh
git submodule update --init --recursive
cmake --preset macos-debug
cmake --build --preset macos-debug
ctest --test-dir build/macos-debug --output-on-failure
open "build/macos-debug/apps/desktop/producer_desktop_artefacts/Debug/DirectMusic Producer.app"
```

## 主な配置

| 配置 | 内容 |
| --- | --- |
| `apps/desktop/` | JUCEアプリと編集画面 |
| `modules/` | music、engine、project、formatsの4責務 |
| `tests/`、`tools/` | 新製品の試験・補助処理 |
| `docs/` | 現行設計、採用判断、開発手順 |
| `legacy/windows/` | 旧Windowsソース・試験・スクリプト・解析記録 |
| `build/`、`local/` | Git対象外の生成物・開発用データ |

## Windows再構築の記録

[旧README](legacy/windows/README.md)と[旧資料索引](docs/reference/windows-recovery.md)を参照してください。旧コマンドの作業ルートは`legacy/windows/`です。旧資料・証拠の内部配置を保っていますが、Git対象外だった原版素材や録音は同梱していません。
