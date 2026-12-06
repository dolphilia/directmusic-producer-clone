# Project Tree・共用表・文書フォームのスクロール

Project Treeと共用一覧・表、Band、DLS Instrument、Pattern、浮動Propertiesの可視範囲、行移動、クリップを共用コンポーネントで管理する。行選択と既存の編集コマンドは同じ入口を使う。JUCEのスクロールバーが保持する入力範囲をReskiaの表示へ同期し、プログラムから移動したときもつまみを更新する。[可視範囲とスクロール](../../apps/desktop/src/appearance/NativeOutlineViewport.cpp) · [つまみの表示](../../apps/desktop/src/appearance/NativeScrollbar.cpp)

署名済みarm64展開実行ファイルのSHA-256は `1381630d34dde1e68b43f6c46e70ed85ca5a7bbdbbab2c00122aa276f77d8600`、ZIPは `24c2ff1b901e36fa40f68392fc1d920ac03cdbe2328108db5b2d5fbf8d8299ec`。標準160件と比較159件のCTestが通過した。標準の `Viewport` 直接生成は12から2翻訳単位に減り、ChordMapとTimelineに残った。`ScrollBar` の直接生成は3翻訳単位で、静的リンク入力は `juce_graphics` が18、`juce_gui_basics` が5。描画専用70オブジェクトのJUCEヘッダー参照は0件だった。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-document-form-scroll-sync-signed.M4Anlz/)

Project Treeで65番目の試験行を基準に、横393 pt、縦210 ptの移動と先頭への復帰を先行と照合した。階層展開、横移動、縦移動、復帰の各265,512画素が先行と一致した。日本語1×では初回の描画失敗後に復旧した。共用表の先行候補 `c6f29d12…` ではフォルダーの移動・複製とAudioPathの順序変更・経路編集も照合した。先行候補で縦移動の際に残ったつまみの表示差は、今回の範囲同期で解消した。[Treeの比較](../../local/juce-retirement-dec01/appkit-document-form-scroll-sync-proof.HmMfXl/tree/) · [先行のフォルダーとAudioPath](../../local/juce-retirement-dec01/appkit-outline-viewport-proof.h8wLc1/)

ToolGraphの48グループで両ペインのホイール、複数選択とHome／Endを照合した。Patternの列とVariationセルの移動・編集、ScriptのRoutines／Variablesの両端・変数確定・Message Window、PropertiesのLoopの編集・狭い窓でのReset・Undo・別起動を確認した。Bandは英語の独立文書と日本語の埋め込み文書で編集と保存を照合した。[ToolGraph・Pattern・Script・Properties・Band](../../local/juce-retirement-dec01/appkit-document-form-scroll-sync-proof.HmMfXl/)

DLS Instrumentの横移動でPatch入力欄は x=462→326→462 pt、日本語の狭い窓では縦移動・Tab・範囲エラーからの復帰を確認した。英語でEnvelopeを変更して保存し、鍵盤の2音を48 kHzで各24,705フレーム処理して停止後のピークが0であることを確認した。候補265ファイルと試験資料896ファイルをCT2000X8へ保管し、ハッシュと展開後の署名を検証した。[DLSの証拠](../../local/juce-retirement-dec01/appkit-document-form-scroll-sync-proof.HmMfXl/dls/) · [保管台帳](../../local/external-storage/juce-retirement-document-form-scroll-sync-2026-12-04.tsv)
