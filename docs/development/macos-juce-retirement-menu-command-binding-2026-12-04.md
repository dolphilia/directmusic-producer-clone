# メニューの項目モデルからJUCEのコマンド管理型を外す

標準の項目モデルはコマンドの実行関数、表示用ショートカット、AppKitに渡すキーと修飾キーを保持する。コマンドの登録先、項目の有効・選択状態、キー割当はメニュー生成時に既存のアプリケーションコマンドから取得する。主窓内とmacOSのメニュー、Waveの右クリックからこの接続を使い、コマンドへの通知は従来と同じメニュー起点で非同期に行う。比較版は従来のJUCEメニューを使う。[項目モデル](../../apps/desktop/src/appearance/MenuModel.h) · [コマンドとの接続](../../apps/desktop/src/appearance/MenuModel.cpp) · [メニューへの提示](../../apps/desktop/src/appearance/ClassicContextMenu.h)

署名済みarm64展開候補 `7bddd59bf54478dc8786a1ed1967a88e6e83bfc5aaf5a6b8080e1553aa296dc0`。ZIPは `17f198e092881bd89377eff8b91a0736a1ba939fba460fd27820c22bfdd9a1fd`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトにJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-menu-command-binding-signed.8PfFvN/) · [外付け保管台帳](../../local/external-storage/juce-retirement-menu-command-binding-2026-12-04.tsv)

英語2×と日本語1×で主窓内のFile／Edit／Viewの切替と、子窓メニューから復元・最小化・閉じる操作を照合した。macOSメニューではファイル読み込みの一覧、無効状態、Wave Variation 7の確定、設定、参照プロジェクトを開く操作と取消しを日英で確認した。英語では⌘,からの設定、EditのInsert NoteとUndoの有効化、編集後の終了取消しと破棄も確認した。最初の英語試行ではファイルダイアログに送ったEscで閉じるところまで確認できず、ダイアログを検出してから操作する再試行で通過した。[日英の実操作と最初の試行](../../local/juce-retirement-dec01/appkit-menu-command-binding-proof.LmU7cf/)
