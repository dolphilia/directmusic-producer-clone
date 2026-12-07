# リポジトリ構成

状態：2026-11-10、配置変更後、JUCE導入・4ライブラリ・Macアプリと試験を実装。機能の再構築は継続中。

| 配置 | 責務 |
| --- | --- |
| `apps/desktop/` | macOSアプリ、AppKit／Reskiaの編集画面、文書と再生の接続 |
| `modules/music/` | 曲、音符、テンポ・拍子、和声、Pattern、音符生成 |
| `modules/engine/` | 再生プラン、Transport、音声・MIDI、デバイス |
| `modules/project/` | 編集コマンド、履歴、保存復元、資産参照 |
| `modules/formats/` | SMF、WAV、RIFF、旧DirectMusicの入出力 |
| `tests/` | 新製品の単体・接続・音声試験、追跡するfixture |
| `tools/` | fixture生成、音声解析等の開発補助 |
| `cmake/` | 共通ビルド設定の置き場所 |
| `third_party/` | commitを固定する外部依存。JUCE 9.0.5のsubmodule |
| `docs/` | 現在の設計、採用判断、開発手順、提案、資料索引 |
| `legacy/windows/` | 独立した旧Windows再構築環境 |
| `build/` | Git対象外の生成物 |
| `local/` | Git対象外の取得物、録音、調査・実験データ |
| `local/integration-libraries/` | 退役後の統合で編集し、静的リンクする自作Cライブラリの作業用コピー。[統合手順](../plans/macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業) |

## 依存方向

```text
desktop ──→ project ──→ formats ──→ music
   │            └────────────────→ music
   └──────→ engine ──────────────→ music
```

`music`はJUCE、OS API、GUI、ファイルパスへ依存させない。`engine`は音声系のJUCEを利用し、文書保存や編集画面を呼ばない。`project`と`formats`から`engine`へ逆依存しない。アプリが文書から再生への接続を組み立てる。

各モジュールの`include/producer/<module>/`に公開ヘッダー、`src/`に実装と内部ヘッダーを置く。他モジュールの内部ヘッダーを直接includeしない。ターゲット名は`producer_music`、`producer_engine`、`producer_project`、`producer_formats`、`producer_desktop`。

macOS版のAppKit／Reskia構成は `apps/desktop/src/appearance/` と各エディターで組み立てる。Reskiaは文書、部品と窓枠の面を描き、AppKitはメイン窓、浮動Properties、浮動ツールバーとTree、作業領域の子文書ビューを管理する。AppKitのビューがフォーカス、入力、コマンドを受け取り、各エディターが文書と音声の処理を既存モジュールへ渡す。[JUCE描画退役の完了計画](../plans/macos-juce-rendering-retirement-completion-plan.md)

macOS標準構成のプラグイン列挙・音声処理・保存状態は `apps/desktop/src/playback/PluginRack.cpp` でJUCEの音声専用ホストを使う。汎用パラメーター画面は製品のReskia部品が描き、プラグインが提供する専用ビューは `apps/desktop/src/appearance/` のAppKit窓が提示する。VST3のAppKit接続は固定JUCEが保持する同一インスタンスの `IPlugView` をSDK経由で受け取り、既存Projectの状態形式を引き継ぐ。[プラグインホストの実装と試験](../development/macos-juce-retirement-plugin-probe-2026-11-30.md)

HALionの既定音源設定と準備は `apps/desktop/src/appearance/PluginInstruments.cpp` が持つ。MediaBayの参照とVST3ラックは `apps/desktop/src/playback/` に置き、BandとSequenceの共通ブラウザーは `apps/desktop/src/editors/` に置く。`modules/formats` はBandの音色参照を保存し、`modules/engine` はMIDI配信と途中再生の状態復元を担う。VST3 SDKとHALion固有の操作はデスクトップ側で完結する。[HALion共有ラックの採用判断](../decisions/0011-halion-default-instrument.md)

## 新旧の境界

[Mac先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)と[原版GUIへの近似計画](../plans/macos-original-gui-refinement-plan.md)は同じ配置を使う。`project`にProducer文書session、`formats`に互換RIFF、`music`に音楽モデル、`engine`にMacの演奏処理を置く。互換文書の保持したRIFFと既知fieldを編集の正本とし、新JSONへの全面変換を前提にしない。Mac固有の設定はsidecar等へ分ける。

ルートCMakeは新製品用。旧WindowsのCMake、preset、ソース、試験、スクリプト、資料は`legacy/windows/`内で相対配置を保っている。通常のMac構成では旧環境を追加せず、新コードから旧ソースを直接include・リンクしない。

旧実装を参考に機能を抽出するときは、型・OS依存・公開API・試験を新しい責務へ適合させる。移動だけで旧コードが移植されたとは扱わない。

旧資料のパスは当時の作業ルートに対するものとして読む。過去の証拠のhashや参照パスを一括で書き換えず、[旧資料索引](../reference/windows-recovery.md)から辿る。

## 現段階の実装

JUCE submodule、`.app`、4静的ライブラリ、23件のCTestを追加した。空の下位構造は実ファイルが生じた単位で追加する。実装範囲と検証結果は[実装記録](../development/reconstruction-progress-2026-11-10.md)を参照する。画面と文書の保持だけで、対応editorやruntimeまで完了したとは扱わない。

採用理由は[構成の採用記録](../decisions/0002-repository-layout.md)、現在のコマンドは[開発環境](../development/building.md)、実施順序と受入条件は[Mac先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)を参照する。
