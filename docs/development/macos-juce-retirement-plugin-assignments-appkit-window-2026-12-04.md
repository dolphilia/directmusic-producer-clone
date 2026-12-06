# Plug-in InstrumentsのAppKit独立窓

割当一覧、Instrumentの候補、PChannel数値欄と4ボタンをAppKitへ直接配置した。外枠と本文から埋め込みpeerを外し、一覧の行とスクロールバーを共用のReskia部品に接続した。Scan、Assign、RemoveとOpen Editorは既存の音源処理を使う。[独立窓](../../apps/desktop/src/appearance/NativePluginAssignmentsWindow_mac.mm) · [割当処理](../../apps/desktop/src/appearance/PluginInstruments.cpp)

署名済みarm64展開候補のSHA-256は `3ce65787cf1ff6388f25c5624d041181566d98e0f1f876ba2d85a9d7b1360e0f`、ZIPは `791010f5536ab43fb7194d83420667388c17637dbd3bc9418cdbe9eeaeeca315`。標準Release160件と比較構成159件のCTestが通過した。標準の `Viewport` 直接生成は17から16翻訳単位へ減り、描画専用64オブジェクトのJUCEヘッダー参照は0件だった。標準リンクの `juce_graphics` 18入力と `juce_gui_basics` 5入力を引き継ぐ。[署名・CTestと監査](../../local/juce-retirement-dec01/appkit-plugin-assignments-window-signed.jECyY9/)

英語2×でPChannel 7をTabで確定してInstrumentへ移り、9をEscで取り消した。Scanした候補から試験用VST3を選んで7をAssignし、行を選んでRemoveした。PChannel 11〜19を追加し、合計11行の先頭・末尾へHome／Endで移り、数値欄に1／19が反映されることを確認した。次の起動でも先頭・末尾の割当が開き、48 kHzで非ゼロ57,229フレーム、停止後ピーク・外部callback欠落・期限超過0を確認した。1200×648 pxの診断PNGを採取した。[Scan・一覧・別起動と再演奏](../../local/juce-retirement-dec01/appkit-plugin-assignments-window-proof.fJuTcl/native-scan-en2/)

英語2×の割当窓は位置 (385,243)、600×352 ptで先行と一致した。英語でParameter Probeの0.65→0.50、日本語1×でRouting ProbeのBypassをOn→Offに変更し、それぞれ汎用窓の閉鎖後にOpen Editorへフォーカスが戻った。別起動の値、48 kHzの再演奏、0〜3,072 tickのステレオWAVを確認した。WAVは各先行の `b231dbf6…`、`b3ac4933…` と一致した。日本語の割当窓の背景と行、汎用面の初回描画失敗は状態表示から復旧した。一時配置したVST3は試験後に回収した。[日英の汎用窓と比較](../../local/juce-retirement-dec01/appkit-plugin-assignments-window-proof.fJuTcl/)

署名候補265ファイルと検証資料267ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-plugin-assignments-window-2026-12-04.tsv)
