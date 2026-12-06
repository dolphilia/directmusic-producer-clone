# macOS版のネイティブサービスと保持型UI

## AppKitの接続

- Finderのファイル貼り付けは `ProjectFiles` が `libfileclipboard` をUIスレッドで使う。非同期取得の完了時にProjectと挿入先、選択のリビジョン、ペーストボードの変更番号を照合し、既存のTreeコマンドにファイルを渡す。 [Finder貼り付けの記録](../development/post-juce-finder-paste-2026-12-06.md)
- SMFのOpenは `AppKitOpenFileSheet` が `libfiledialogbridge` で親窓に取り付ける。パネルが返したファイルは既存のSMF入口で読み込む。単一SMFの公開は `libatomicwrite` が担当する。パネルで選んだ新規作成と置換を既存コマンドが区別し、公開の成功後に通知する。 [SMF Open](../development/post-juce-smf-open-2026-12-06.md) · [SMF書き出し](../development/post-juce-smf-atomic-2026-12-06.md)
- 単一文書の保存では `Document` が内容と保存時点を管理し、デスクトップから渡す `libatomicwrite` の公開処理はファイルの置換を担当する。`Session` は公開の成功後に準備済みの文書と参照を確定する。 [単一文書の保存](../development/post-juce-document-save-2026-12-06.md)
- 浮動のSynth Status、Project Tree、Propertiesの親子関係は `libwindowhost` が管理する。借用した親窓の寿命に従って子窓を閉じ、Propertiesは既存のAppKit窓を取り付ける。文字編集欄はAppKitのフィールドエディターやテキストビューを使う。 [浮動窓](../development/post-juce-windowhost-auxiliary-2026-12-06.md) · [IMEの実装調査](../development/post-juce-ime-input-inventory-2026-12-06.md)

## 配置と操作の共有

`ClassicContextMenu` は製品コマンドのラベル、有効状態、チェックと子項目を、AppKit表示用の行へ変換する。`ClassicChoicePopup` は親子のパネルとその起点を一つの `UicContext` に登録する。画面の左上を原点とする論理ポイントで保持し、Clayが返した行配置、ビューのスクロール量とクリップを、Reskiaの描画、ポインターの当たり判定、AX項目の画面矩形に使う。上にある子パネルを先にヒット判定し、コマンドの実行前にコアで有効状態を確認する。 [メニュー実装](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm) · [レイアウト実装](../../apps/desktop/src/appearance/RetainedMenuLayout.c)

パネルの開閉とキーボードイベントはAppKitが担当する。メニューが見えている間、Treeは前面メニューの行をアクセシビリティフォーカスとして公開する。同じ行のAX要素は選択が変わっても再利用し、メニューを閉じると操作を無効にする。VoiceOverのカーソルは無効なコマンドにも移動できる。チェック済みのコマンドはmacOSのメニューマーク属性を返す。AppKitへのメニュー開閉・項目選択通知と、既存のTreeフォーカス復帰を組み合わせる。 [TreeのAppKit入力とAX](../../apps/desktop/src/appearance/AppKitProjectTreeRows_mac.mm) · [VoiceOverの照合](../development/post-juce-voiceover-pinned-release-2026-12-06.md)

SettingsのKeyboard Shortcutsでは、メニューとコマンド一覧を同じ行配置に接続する。列の幅、コマンドと割当、列の横スクロールは既存のSettingsが所有する。チェックボックスのAppKitビューがクリック・キー・AXを受け、`RetainedClassicCheckbox` がコアの切替を一度実行する。Settingsは `ApplicationSettings` を通して保存し、File PropertiesのCacheは既存の文書編集とUndo／Redoに通知する。 [Settings](../../apps/desktop/src/appearance/NativeSettingsWindow_mac.mm) · [File Properties](../../apps/desktop/src/editors/NativeFileProperties_mac.mm)
