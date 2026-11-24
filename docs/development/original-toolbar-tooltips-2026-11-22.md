# 原版ツールバーのツールチップ調査

2026-11-22（JST）。RTL9210B-CG上のCrossOver 26.3.0.39832と既存の`DMP-53900`ボトルを使用した。ランチャーからDirectMusic Producer 5.3.0.900を起動し、QuickStartの作業コピーで`heartland.sgp`を開いた。原版実行ファイルのSHA-256は`fad2eec4d5dacd3bfd67694ea63ca169517902b73e30d283998cf7726e41c011`。Projectと参照ファイルのハッシュは操作の前後で一致した。[起動環境](original-producer-macos-runtime-2026-11-22.md) · [ツールバー全体](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/original/heartland-top.png)

## 待ち時間と表示の条件

CoreGraphicsでポインターを移動し、原版プロセスが所有する高さ19 ptのツールチップ窓を16 ms間隔の待機を挟んで検出した。各記録に最後の未表示時刻、最初の表示時刻、ポインター座標、ポップアップの矩形を保存した。数値はホスト画面で最初に観測した時刻で、OSと採取の遅延を含む。初回巡回64地点に、順序を入れ替えた14地点、連続移動15地点、表示継続4地点、Secondary選択後の10地点を追加した。

| 試行 | 観測結果 |
| --- | --- |
| ツールバー外で待ってから対象へ移動 | 初回巡回の通常群28件は517〜557 ms。順序を変えた14件は525〜565 ms。連続移動試験の先頭は600 ms。 |
| 表示中に別の対象へ直接移動 | 14件で130〜150 ms。Standard内、StandardからTransport Controls、Transport ControlsからTransport Optionsの移動を含む。 |
| 表示後にポインターを静止 | New、Bookmarksの選択欄、Play From Start、Play Cursorの4件で4,983〜5,008 ms後に消えた。 |
| コンボボックスの本体と矢印 | 本体の直後に同じコンボの矢印へ移った巡回では出なかった箇所があった。別の部品を挟んで矢印から入ると本体と同じ文言が出た。Current TempoとSecondary枠数の上下ボタンも同じ案内を共有した。 |
| 表示位置 | ボタンではポインターの約19 pt下に表示。選択欄では欄の下に中央寄せで表示。CrossOverでは白地、灰色の細い枠、黒い文字を観測した。過去のWindows実機画像では淡黄色の背景が見える。 |

[初回巡回](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/original/initial.jsonl) · [順序を変更した追試](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/original/reverse.jsonl) · [連続移動](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/original/warm.jsonl) · [表示継続](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/original/duration.jsonl) · [過去のWindows実機画像](../../legacy/windows/docs/analysis/original-gui/figures/out-24-bird-secondary.jpg)

## 各ツールバーの文言

以下は原版の画面から転記した。括弧内のキーは原版の割り当て。無効表示のRemove Bookmark、Transition、未割当のSecondary再生などでも案内が出た。

| ツールバー | 要素 | 原版の表示 |
| --- | --- | --- |
| Standard Toolbar | 新規 | `New (Ctrl+N)` |
| | 開く | `Open Project (Ctrl+O)` |
| | 挿入 | `Insert Files (Ctrl+I)` |
| | 保存 | `Save Project`、`Save File (Ctrl+S)` |
| | Tree | `Toggle Project Tree (Shift+F11)` |
| | 整列 | `Tile Horizontally`、`Tile Vertically` |
| Bookmarks | 選択欄と矢印 | `Go To Bookmark` |
| | 追加、削除、全削除 | `Create Bookmark`、`Remove Bookmark`、`Remove All Bookmarks` |
| Transport Controls | 選択欄と矢印 | `Select Transport` |
| | 先頭から再生、再生 | `Play From Start (Alt+<)`、`Play (Alt+>)` |
| | 録音、A/B | `Toggle Recording (Alt+?)`、`Transition. (Alt+") Right click to set options.` |
| | テンポ欄、上下ボタン | `Current Tempo` |
| | 倍率 | `Tempo Modifier. Right click to change.` |
| Transport Options | AudioPath欄と矢印 | `Select the default audiopath.` |
| | メトロノーム、再生カーソル | `Toggle Metronome. Right click to set options.`、`Toggle Play Cursor` |
| | MIDI切替、設定 | `Toggle MIDI`、`MIDI/Performance Options` |
| Output Status | All Notes Off | `All Notes Off. Right click to remove all status buttons.` |
| Secondary Segment Toolbar | 枠数の数値欄と上下ボタン | `Number of Secondary Segments` |
| | 枠番号1〜4 | 1.65秒の採取範囲で表示なし |
| | セグメント選択欄1〜4 | `Select Segment`。矢印は枠1・3・4で別入口として再確認 |
| | 再生ボタン1〜3 | `Play. (Ctrl+Alt+1) Right click to set options.`。枠2・3では数字が対応。枠1は未割当とMotif選択後で同じ |
| Synth Status | CPU、Voices、Memory Use、Latency | 停止中の1.65秒の採取範囲で表示なし |
| | Reset | `Reset peaks` |
| Wave/MIDI Export Toolbar | Wave・MIDIのファイル名欄 | 出力先未選択で、1.65秒の採取範囲で表示なし |
| | Waveの出力先と収録 | `Set Wave Filename`、`Start or stop export to wave file` |
| | MIDIの出力先と収録 | `Set MIDI Filename`、`Start or stop export to MIDI file. Right click to set start time.` |
| DLS Conditions (Audition) | 選択欄と矢印 | `Select DLS Conditions (Audition)` |
| | 追加、削除、編集 | `Add Conditions`、`Delete Conditions`、`Edit Conditions` |

[原版の個別画像](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/original/initial) · [Secondaryの選択後追試](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/original/selected.jsonl)

このCrossOver環境では、PrimaryとSecondaryの再生を試した後も再生が進まず、Output StatusのPChannelボタンは生成されなかった。再生中のTransportとSecondaryの停止案内は過去のWindows実機記録を参照した。Secondaryの枠4の再生ボタンは固定幅で右端から切れていた。録音中と収録中の文言および浮動時の待ち時間は、この原版試行では未採取。[CrossOverの再生試行](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/original/play-attempt-preview.png) · [PrimaryとSecondaryのWindows実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#primary-と-secondary-の開始停止) · [Output StatusのWindows実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#output-status-の一覧とメーター)

## macOS版への反映

固定・浮動を通してツールバー共通のツールチップ表示を使用する。初回500 ms、次の項目へ移ったとき100 ms、連続表示の上限5秒を設定した。コンボボックスと枠数は内部の子要素を一つの対象として扱う。クリック、スクロール、ドラッグ、モーダルの表示中は、ツールチップが操作を覆わないようにした。macOS側の背景色は既存のSecondaryとWindows実機画像に沿って淡黄色にした。[共通の表示実装](../../apps/desktop/src/Main.cpp)

展開・停止・収録などの状態別案内、実際のmacOSのキー割り当て、Workspace ToolbarやPChannelボタンの案内を使う。原版でポップアップを観測できなかったSynth Statusの数値欄についても、macOS側にあったCPU算定やレイテンシーの補足文を表示対象に含めた。空の収録ファイル名欄には文言を出さず、出力先がある場合は既存のフルパスを表示する。

900 ptのReleaseで10本のツールバーから19項目を連続操作した。無効ボタンを含めて全件表示され、初回の検出は562 ms、連続移動は132〜174 msだった。静止中の表示は5,012 ms。Primary再生中の停止案内、DLS Conditions浮動時の表示、コンボを展開している間の抑止、ドラッグとホバー終了時の消去を確認した。CTestは154件成功。[GUI照合結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/macos/accepted-results.log) · [macOS版の表示例](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/macos/accepted/all-bars/secondary-play-disabled.png) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/macos/ctest.log)
