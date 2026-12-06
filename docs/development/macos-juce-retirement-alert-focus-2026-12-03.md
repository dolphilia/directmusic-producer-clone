# Tree・BookmarkのAppKit警告窓とAudioPathの復帰

Delete File、Revert to Saved、Delete ProjectとRemove All BookmarksをAppKitが所有する親子窓に移した。初回候補 `40aa46ff…` で警告窓を二重に表示する問題を確認した。標準AlertWindowの外観更新で入力peerが作り直されていたため、AppKitが所有する場合の窓のスタイルと外観更新をそろえた。AudioPathのPaletteでは行をクリックした際に入力フォーカスを引き取り、警告後にもReturnで選んだ効果を開けるようにした。[警告窓](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Palette](../../apps/desktop/src/editors/AudioPathEditor.cpp)

署名展開候補の実行ファイルは `5e43bdb447e440c2ee6a6d54732c9447a86c6f2847dcbb1025bf0cc4087fb141`、ZIPは `69f6b9c53513795691268de48ce02abcca1133d717e2d72b74ecf9b88879f0d9`。標準160件、比較159件のCTestが通過した。保管先で候補253ファイルと試験資料215ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-alert-focus-2026-12-03.tsv)

- 英語2×で各警告が一つだけ開くことを確認した。Delete FileのEscと診断PNG、3ボタンのDelete Projectで既定のCancelをReturnで選び、両操作の前後でProject一式が全バイト一致した。Revert to SavedはVelocity Studyの未保存編集を破棄し、保存済みの入力に一致した。
- Remove All Bookmarksは英語2×で確定・保存し、別起動で空の一覧を確認した。日本語1×で初回サーフェス作成失敗から復旧し、EscでProject一式を保持した。試験後に2×へ戻した。
- AudioPathのInsert New EffectをPaletteで開始し、空の効果名の警告を閉じた後、FileOutput行へフォーカスを戻してReturnで開き直した。重複警告後の再試行で名前のUnicode入力と文字数制限、別のバッファへの追加、Undo／Redo・保存と別起動を照合した。保存AUPのSHA-256は `1301c3dbc2892099ac72e923cc4255c565846e9e675b6a4a7dcb8ef03ff8df56`。
