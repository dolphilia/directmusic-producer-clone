# Scriptルーチンの複数選択一覧

標準のScript Routinesから `juce::ListBox` を外し、共用一覧の複数選択、キー、文脈メニューとAXを既存のルーチン操作に接続した。Scriptの変数表には従来の表ホストを使う。[Scriptの一覧](../../apps/desktop/src/editors/ScriptRows.h) · [共用一覧](../../apps/desktop/src/appearance/NativeSelectionList.h)

arm64署名済み実行ファイルは `cd460bf8c8edc255b7335b3e80e4a032facee07a361cbee79191da197ae3f89c`、ZIPは `2a86a38047c9ad906c19b346feb09940c983cc6d06548a37582949566e98f00a`。標準160件と比較159件のCTestが通過した。標準の直接 `ListBox` 生成参照を持つ翻訳単位は6から5へ、`Viewport` は14から15へ変わった。標準リンクは `juce_graphics` 18入力と `juce_gui_basics` 5入力だった。[候補と監査](../../local/juce-retirement-dec01/appkit-script-routine-list-signed.uBkJDn/)

`Script Audition Proof.pro` の `Scene Controller.spp` を開いた。英語1280 pt・2×で初期、Shift＋下、単一選択に戻した状態、Cmd+A、Home、一覧上下端の7状態を先行 `8f82e280…` と比較した。各状態482,688画素とAXは一致した。AXダンプでは両候補とも選択フラグを取得できなかったため、Shift＋下とCmd+Aの選択状態は可視行の背景色を個別に照合した。日本語900 pt・1×ではルーチン・変数・メッセージ面の初回障害から復旧して同じ操作を続けた。[画像と比較記録](../../local/juce-retirement-dec01/appkit-script-routine-list-proof.03LNb3/)

ReturnとCtrl＋R、右クリックメニューの取消し、変数の取消しと確定、MissingAliasの実行後にCountが維持されること、Message Windowの先頭・末尾への移動とClear、閉じた後のルーチン一覧への復帰を確認した。旧試験手順で変数シートを独立AX窓として取得できず、主窓配下を読むよう修正した。日英の実行前後でProjectと参照ファイルのハッシュは一致した。

候補は48 kHzのCore Audioコールバックで、英語で非ゼロ38,808フレーム、日本語で42,336フレームを記録した。両試行で外部コールバック欠落、音声処理の期限超過、ルーティング欠落は0件だった。[英語の音声ログ](../../local/juce-retirement-dec01/appkit-script-routine-list-proof.03LNb3/candidate-modal-verified-en2/playback.json) · [日本語の音声ログ](../../local/juce-retirement-dec01/appkit-script-routine-list-proof.03LNb3/candidate-modal-verified-ja1/playback.json)

署名候補265ファイルと試験資料671ファイルをCT2000X8へ保管し、全ファイルのハッシュと展開後の署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-script-routine-list-2026-12-04.tsv)

## 2026-12-05の独立子文書

独立方式ではScript RoutinesをAppKitの子文書ホストへ直接載せた。既存のルーチン選択・実行モデルを使い、Shift＋下、Cmd+A、Home、上下スクロール、右クリック、Return、Space、Control＋Rを接続した。既存のTab順との接続を残し、英語でCall Routine(s)との往復を確認した。Message Windowのボタンはマウスで押しても一覧のフォーカスを保持する。Message WindowとF1 Helpを閉じると、開く前に選択していたルーチン一覧へフォーカスが戻る。Script本文と変数表はこの候補で引き続き既存の編集用ホストを使う。[実装](../../apps/desktop/src/editors/ScriptEditor.cpp) · [補助窓のAXと画像](../../local/juce-retirement-dec01/appkit-native-script-routines-proof.POEwKS/messages-auxiliary-en2/)

受入候補のarm64実行ファイルSHA-256は `b7c5e1ac058945f5fc40c9226fe495f696ea41e6e104c596be9eeb0df4e0ca4e`、ZIPは `5439047c4ff3c8c3e386d211b7cd77a5233158a7eb90790fd8af849174d9dfb8`、配布実行ファイルの `__text` は `6bfa95c9106508aece3fd4fad33e7d52427ac4b26592f3ae6d7705c8044aad8f`。標準160件と比較159件のCTestが通過した。アプリ側74オブジェクトのJUCE描画・文字・画像への直接参照、描画用140オブジェクトのJUCEヘッダー依存、81オブジェクトの旧JUCEコマンド型の参照は各0件だった。JUCEのリンク入力は `juce_graphics` 18件、`juce_gui_basics` 5件。[候補と監査](../../local/juce-retirement-dec01/appkit-native-script-routine-messages-signed.gFztm3/)

`Script Audition Proof.pro` の `Scene Controller.spp` を英語1280 pt・2×の独立と共有、日本語900 pt・1×の独立で開いた。独立の英語は先行 `5561c684…` と比較し、初期、複数選択、単一選択、全選択、Home、一覧上下端の本文433,540画素ずつがすべて一致した。スクロールバー領域19,080画素中の差分は2,950〜2,974画素で、選択位置と上下端への到達は一致した。日本語ではルーチン・変数・Message Windowの初回描画失敗から復旧した。macOSの別ウィンドウがClearのクリック位置に重なった回を記録し、同じ候補の再実行でAXのClearを押して空表示への更新を確認した。[画素比較](../../local/juce-retirement-dec01/appkit-native-script-routines-proof.POEwKS/messages-routine-pixel-comparison.tsv) · [日本語の実行記録](../../local/juce-retirement-dec01/appkit-native-script-routines-proof.POEwKS/messages-confirm-independent-ja1/)

3試行とも、変数の取消し・確定、MissingAlias、ルーチン実行後の `Count` 17→22、Message Windowの上下とClear、閉鎖後に一覧へ戻るAXを確認した。各試行の素材6ファイルのSHA-256は実行前後で一致した。48 kHzのCore Audioコールバックでは英語独立38,808、日本語独立39,312、英語共有43,848の非ゼロフレームを記録し、外部コールバック欠落、処理の期限超過、ルーティング欠落は各0件だった。候補268ファイルと試験資料1,141ファイルをCT2000X8に保管し、全ファイルのハッシュと展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-script-routines-2026-12-05.tsv)

## 2026-12-05の独立変数表

独立方式のVariablesでは表本体、セル、選択、クリック、スクロールをAppKitへ移し、Name／Valueの見出しを既存の表配置から供給した。英語1280 pt・2×と日本語900 pt・1×で、Nameの選択、Valueからの編集、Control＋E、Return、自動スクロールの上下端、右クリックの取消し、`Count` 7→17の確定と取消しを試した。英語ではTabとShift＋TabでSet Variableとの往復を確認した。日英とも、入力シート、Message WindowとF1 Helpを閉じた後に `AXTable Script Variables` へ戻った。日本語の試行で表の初回描画失敗を起こし、AppKitの状態表示から復旧した。[実装](../../apps/desktop/src/editors/ScriptEditor.cpp) · [英語の操作・AX](../../local/juce-retirement-dec01/appkit-native-script-variable-rows-proof.lqdKLO/auxiliary-en2/) · [日本語の操作・AX](../../local/juce-retirement-dec01/appkit-native-script-variable-rows-proof.lqdKLO/auxiliary-ja1/)

先行 `b7c5e1ac…` と比較した英語2×の初期値、確定値、下端の3状態で、各見出し35,904画素と各本文394,944画素が一致した。スクロールバーの計測領域18,392画素の差分は3,792〜3,828画素だった。英語2×で独立と共有のScriptルーチン実行、変数の反映とMessage Windowを再試験した。48 kHzのCore Audioコールバックで独立41,328および共有44,856の非ゼロフレームを記録し、外部コールバック欠落、処理の期限超過、ルーティング欠落は各0件だった。日英の4試行で素材6ファイルのSHA-256は操作前後で一致した。[画素比較](../../local/juce-retirement-dec01/appkit-native-script-variable-rows-proof.lqdKLO/focus-variable-pixel-comparison.tsv)

arm64実行ファイルのSHA-256は `fcf77e9c76cc6e4f8093d583a978f9bea25dcdeb0cbd0800056443c04c57519a`、ZIPは `c2d3aaad9aa60511c835631167f0da5c0c82f11dc452ae4611569cdb34f78c23`、実行ファイルの `__text` は `cbf272ff175c642f2c2dde0fb8e2f1d9741be9dcab7bd3f622bd54127ea13ae9`。標準160件、比較構成159件のCTestが通過した。直接描画参照は製品74オブジェクトで0件、描画用140オブジェクトのJUCEヘッダー依存と製品81オブジェクトの旧コマンド型参照は0件だった。標準の `juce_graphics` 18入力と `juce_gui_basics` 5入力を引き継ぐ。候補268ファイルと試験資料399ファイルのハッシュ、保管先の展開候補の署名を照合した。次はScriptのSource、見出し、操作ボタンを独立子文書へ直接載せて文書の埋め込みpeerを外す。[候補と監査](../../local/juce-retirement-dec01/appkit-native-script-variable-focus-signed.MPB1U8/) · [保管台帳](../../local/external-storage/juce-retirement-native-script-variable-focus-2026-12-05.tsv)
