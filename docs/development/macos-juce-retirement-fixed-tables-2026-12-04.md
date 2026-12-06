# SettingsとScriptの固定列の表

SettingsのショートカットとScript DesignerのVariablesを共用の表につないだ。列幅と横位置、行の表示範囲、選択、キー、セルのAXを共用する。ScriptではNameで行を選び、ValueのクリックやReturnで既存の編集窓を開く。Context MenuのSet Variable、セッションの変更、診断とRoutineの実行は既存の経路を使う。[共用表](../../apps/desktop/src/appearance/NativeFixedTable.cpp) · [Scriptの接続](../../apps/desktop/src/editors/ScriptEditor.cpp) · [Settingsの最初の候補](macos-juce-retirement-settings-shortcut-table-2026-12-04.md)

arm64署名済み実行ファイルは `05981a885f28d845f5d8ddb599997d7ab34371ff4f112cf887850975ba2b7c53`、ZIPは `971f17c3cf22b32cc2bc677826696808f36cabe730905e987d0eedc1282ff4b4`。標準160件と比較159件のCTestが通過した。`TableListBox` の直接生成は広く共有する前の7翻訳単位から5に減り、共用表からの `Viewport` を含む直接生成は18翻訳単位だった。描画専用61オブジェクトのJUCEヘッダー参照は0件。リンクには `juce_graphics` 18入力、`juce_gui_basics` 5入力が残った。[署名候補と監査](../../local/juce-retirement-dec01/appkit-fixed-tables-signed.SLI9EO/)

Settingsでは英語2×の押下、選択、先頭と末尾、縦ホイール、列メニューの取消しと実行、横の両端、分類への復帰を先行 `9198fe92…` と比較した。表全体は12状態で各277,492画素が一致した。横右端では見出しと行の261,440画素が一致し、右側のバー付近に672画素の差があった。日本語1×では列メニューの初回描画障害から復旧した。[Settingsの試験と画素](../../local/juce-retirement-dec01/appkit-fixed-tables-settings-proof.QEgUR8/)

Scriptは `Script Audition Proof.pro` の `Scene Controller.spp` でVariablesの両端を表示し、`Count` 7の変更の取消し、17の確定、Value列からの再表示、末尾の `ZZValue32` をReturnで開く操作、右クリックを確認した。次にCtrl+Rで `StartScene` を実行し、値22とMessage Windowを照合した。英語の比較範囲ではCountと末尾の変数の各36,784画素、1×のCount 9,196画素が一致し、変数行のAX幅は1 pt狭くなった。日英で元ファイルのハッシュは維持された。日本語では初回表描画障害からの復旧を確認した。48 kHzの候補で測定した時点の非ゼロ出力は英語44,856、日本語40,320フレームで、外部callback欠落、期限超過、配送欠落は両方0件だった。[Scriptの日英試験と画素](../../local/juce-retirement-dec01/appkit-fixed-tables-script-proof.IgrOUM/)

署名候補265ファイルとScript 272ファイル、Settings 215ファイルをCT2000X8に保管し、ハッシュと展開後の署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-fixed-tables-2026-12-04.tsv)
