# JUCE描画退役後のCライブラリ導入と保持型UI移行計画

2026年12月4日策定、12月6日の退役完了判定を受けて着手順と受入条件を確定。対象は `apps/desktop` のmacOS C++版。退役完了時の画面・操作・文書互換性を基準に、OSサービスを自作Cライブラリへ移し、ネイティブ窓の寿命管理を共通化する。Project Treeの行メニューから保持型UIを導入し、メニューの描画順と入力先を同じ構造で管理する。各段階で音楽・文書モデル、再生エンジン、既存の製品コマンドを引き継ぐ。 [JUCE描画退役の完了計画](macos-juce-rendering-retirement-completion-plan.md) · [リポジトリ構成](../architecture/repository-layout.md)

## 1. 着手条件と順序

**2026年12月6日、本計画の製品導入・統合受入・ライブラリの引継ぎを完了した。** 段階1のOSサービス、段階2の浮動3画面、段階4のProject Treeと段階5のSettings・一覧・File Propertiesを製品へ接続した。日英のVoiceOverで無効・チェック状態と操作を照合し、確定コミットから展開する標準Releaseでクリーンビルドと配布候補の検証を行った。段階3はカスタム文字入力欄の導入まで採用保留とし、試験範囲を記録した。 [同一候補の統合受入](../development/post-juce-final-acceptance-2026-12-06.md) · [IMEの試験範囲](../development/post-juce-ime-input-inventory-2026-12-06.md)

比較基準は12月6日の署名済み展開Release（実行ファイルSHA-256 `7c2586f8cb58f0c31bf131dab0078eff665dd4045e9d3125f201969a58498610`）。着手前の照合で保管ZIPのハッシュ、既存の展開バンドルの署名・実行ファイル・同梱Reskiaのハッシュ、比較素材16件のハッシュを確認した。各段階の操作比較はこの候補に対応づけて採取した。 [退役完了候補と保管先](../development/macos-juce-retirement-release-2026-12-06.md#構成と署名済み候補) · [比較素材とSHA-256](../development/post-juce-preparation-2026-12-05.md#退役完了候補で使う比較素材) · [Finder貼り付け](../development/post-juce-finder-paste-2026-12-06.md) · [SMF Open](../development/post-juce-smf-open-2026-12-06.md) · [SMF書き出し](../development/post-juce-smf-atomic-2026-12-06.md) · [浮動Synth Status](../development/post-juce-windowhost-synth-2026-12-06.md) · [浮動TreeとProperties](../development/post-juce-windowhost-auxiliary-2026-12-06.md) · [Project Tree行メニュー](../development/post-juce-retained-project-menu-2026-12-06.md) · [統合Releaseの再構成と追試](../development/post-juce-integration-release-2026-12-06.md) · [VoiceOverと標準Release](../development/post-juce-voiceover-pinned-release-2026-12-06.md)

| 順序 | 最初の変更 | 次へ進む条件 |
| --- | --- | --- |
| 0. 比較基準と作業用ソース | 退役完了候補と素材をそろえ、作業用コピーで独立試験を通す。各操作の比較値はその入口を移す直前に採取する | 候補・素材・コピーの来歴が確認済み。まずFinder貼り付けの結果を記録して段階1へ進む |
| 1. OSサービス | 1a. Finder貼り付け → 1b. SMFのOpen → 1c. SMFの単一ファイル出力 | 各入口で正常・取消しまたは失敗・再試行を比較し、文書・出力・フォーカスを照合できる |
| 2. ネイティブ窓 | 主窓に属する浮動Synth Status一箇所に `libwindowhost` を接続する | 親子関係、フォーカス、閉じて再表示、配置の別起動復元を比較できる。シートはPropertiesとTreeへの展開で確認する |
| 3. カスタム文字入力 | 対象欄の有無を確認し、該当する場合に `libimebridge` を一箇所へ接続する | 未確定・確定・取消しと別窓切替を照合。該当欄がなければ採用保留と試験範囲を記録する |
| 4. 保持型UI | Project Treeの行メニューをドック表示から移し、同じコマンドを使って浮動表示へ広げる | 重ね順、画面端、マウス・キー、AX・VoiceOver、OSメニューとの切替を照合できる |
| 5. 段階展開と配布 | Settingsの `Workspace Toolbar` チェックボックスから、共通メニュー・一覧・Propertiesの代表画面へ一件ずつ広げる | 対象とした画面を同じ署名済み展開候補で照合し、保存・性能・音声とGUI依存の監査を通過する |
| 完了後の引継ぎ | 受入済みのソース差分をそれぞれの元リポジトリに反映し、そこでコミットする | 元リポジトリの確定コミットから静的ライブラリを再ビルドし、Producerの接続試験と製品回帰を再現できる |

表は製品の切替順。基準採取と独立試験は並行できる。Openパネルは既存のAppKit窓を親にして段階1で進める。Project Treeのドック側は既存ホストで検証でき、段階2との組み合わせは浮動側で照合する。段階3の採用保留は段階4の着手条件に含めない。

OS機能を切り出す作業は退役中から独立して進め、製品への導入は段階1・2から行う。別リポジトリの切り方、入力とウィンドウ管理の境界、第2バックエンドと製品導入の受入条件は別途整理する。 [OS機能を独立Cライブラリへ切り出す計画](macos-native-services-extraction-plan.md)

## 2. 先行試作から引き継ぐ範囲

| 先行作業 | 確認済み | 製品導入までに追加する確認 |
| --- | --- | --- |
| 自作ライブラリ接続試験 | 作業用コピーを静的リンクしてRelease 8/8。独立試験で実Finderから単一ファイルを取得し、実Open／Saveの確定・取消しを確認済み | 実Finderの複数・対象外混在、製品の通常コマンドと保存結果、カスタム欄を採用する場合の実IME確定。[接続と実窓の記録](../development/retained-ui-project-menu-and-native-operations-2026-12-05.md) |
| `libwindowhost` | 親子窓・閉鎖・倍率取得、浮動Treeの実シートから取消し／ドック復帰とフォーカス復帰 | 浮動Synth Statusの位置・表示状態と別起動、製品の親子窓とシート。[二窓試作の記録](../development/window-host-prototype-2026-12-04.md) |
| 保持型UI＋Clay＋Reskia | 作業用コピーを静的リンクしてRelease 6/6。日英の `Sort Tree`、1×／2×の画素サンプル、狭幅、実macOSメニュー切替、外部AXクライアントで項目を確認済み | 退役完了候補と同条件のメニュー幅・全画素比較、VoiceOverでの読み上げと操作、製品のドック・浮動の両経路。[メニューと実窓の照合](../development/retained-ui-project-menu-and-native-operations-2026-12-05.md) |

独立試験の結果は各段階の着手材料に使う。製品の受入は、退役完了候補と変更後の候補を同じ素材・通常の操作入口で比較して判定する。 [独立試験の構成と保管先](../development/post-juce-local-libraries-2026-12-06.md)

## 3. 自作済みOSサービスの導入

### 3.1 ファイルクリップボード

1. **基準を採取する。** 比較素材の `meter/Meter Study.pro` を試行ごとに `scratch/` へ複製し、`paste/日本語 Segment.sgp` と、`.sgp` 2件＋`Unsupported.txt` の混在を別試行でFinderからコピーする。対象外ファイルだけ、アプリ内でTreeの項目をコピーした場合、Finderでコピーし直した場合も試す。Treeの右クリックと通常の `Edit → Paste` で、項目の有効状態、挿入先、取り込んだパスと順序、選択行、保存・別起動後の結果を記録する。 [素材と操作](../development/post-juce-preparation-2026-12-05.md#退役完了候補で使う比較素材)
2. **ペーストボードの境界だけを移す。** `clipboardProjectFiles` と `projectClipboardChangeCount` の呼び出しを起点に、`producer_desktop` へ `fileclipboard::fileclipboard` を静的リンクする。コンテキストはC++側がメインスレッドで管理する。`fileclipboard_probe` は形式の照会に使い、有効拡張子・実ファイルの判定は既存の製品フィルターで行う。メニューの有効状態は退役候補と比較する。アプリ内コピーの有効性とパス取得で使う変更トークンを同じ取得元にそろえ、`insertProjectPaths` 以下の取り込み処理を引き継ぐ。 [現行のペーストボード境界](../../apps/desktop/src/editors/ProjectFiles_mac.mm) · [Project Treeの取込み](../../apps/desktop/src/Main.cpp)
3. **要求と適用を照合する。** `fileclipboard_read_start`／`fileclipboard_read_take` で結果を受け、`PENDING` はイベントループへ制御を戻してから続行する。要求は一度だけ適用し、Project・要求時の貼り付け先・変更トークンが変わった結果は破棄する。閉鎖では取消しと終了済み要求の回収を行う。パスは `fileclipboard_result_free` の前にコピーする。製品の通常入口で基準と照合し、古い要求を破棄した後に再試行できること、誤ったProjectやフォルダーにファイルが増えないことを関連試験で確認して1bへ進む。 [接続試験と貼り付け判断の試験](../../apps/library-connection-tests/README.md)

### 3.2 非同期ファイルダイアログ

最初の入口は主窓の `Import Standard MIDI File`（`chooseMediaImport(true)`）。比較素材の `smf/RunningStatus.mid` を開き、同じ文書が作られること、取消しでは文書が増えず元の操作に戻ることを照合する。既存のAppKit窓をシートの親として渡し、UIスレッドのコールバック内でパスをコピーする。選択・取消し・失敗を区別し、要求に対応する窓・Project・文書の寿命を確認して既存の完了処理を一度だけ呼ぶ。二重起動、親閉鎖、取消し後の再実行も確認して1cへ進む。複数選択の `Insert Files into Project` と単一出力のSaveパネルは、この受入後に別の変更として扱う。 [現行のFile Panel](../../apps/desktop/src/appearance/AppKitFilePanel_mac.mm) · [実Open／Saveの独立試験](../development/retained-ui-project-menu-and-native-operations-2026-12-05.md)

現行の `AppKitFilePanel` は `runModal`、パネル中の編集メニュー、拡張子の検査メッセージ、補足表示、Performance Optionsのようなモーダル内からの利用を扱う。`libfiledialogbridge` のmacOS実装は親窓付きの非同期シートとして開始する。最初の入口でフォーカス復帰と編集ショートカットを確かめ、補足表示やモーダル内の利用は挙動とAPIの差を整理してから移す。受入では日英のパス・タイトル、初期フォルダーとファイル名、フィルター、拡張子の二重付加、既存ファイルへの上書き確認、取消し後に元の操作を再開できることを確認する。

### 3.3 単一ファイルのアトミック保存

最初は `Export MIDI File...`（`chooseMidiExport`）から出すSMF 1本の公開処理を切り替える。Saveパネル、SMF生成、演奏収録中の保存先衝突チェックを同じ経路で使う。1bの入力から得た同じSMFで新規作成・置換・取消しを照合し、出力バイトが基準と一致することを確認する。書込み・同期・公開に失敗した場合は既存出力を保ち、再試行できることを確認する。排他的な新規作成と既存ファイルの置換を呼び出しごとに選び、公開済みで掃除だけ失敗した場合は最終ファイルの状態を確認してから扱う。ファイル権限、リンク、保存先ボリュームで挙動が変わる場合は差を記録する。 [製品のMIDI書き出し](../../apps/desktop/src/Main.cpp) · [現行のAtomicOutput](../../modules/formats/src/atomic_output.cpp)

次に単一文書の `Document::save` を候補にし、保存失敗時のdirty状態、別名保存の参照付替え、履歴、別プロセスでの読込を照合する。WAVや収録先へ広げる段階で分割書込みとヘッダー差し替えを再試験する。`Session::insertFiles` など、複数出力を準備して `seal` → `publishNew` → 失敗時に `rollbackNew` する処理は別の移行単位とする。単一ファイルAPIが担う公開と、製品が担う複数ファイルの順序・巻戻し・参照更新の契約を先に照合する。 [単一文書の保存](../../modules/project/src/document.cpp) · [Projectの複数ファイル処理](../../modules/project/src/session.cpp) · [保存失敗からの既存の復旧試験](../development/reconstruction-gui-s6-2026-11-12.md)

デスクトップから `Document::save` に `libatomicwrite` の公開処理を渡した。Script文書の通常保存、失敗と再試行、別名保存、相対参照と別プロセスでの復元を前後の候補で照合した。 [単一文書保存の受入](../development/post-juce-document-save-2026-12-06.md)

## 4. ネイティブ窓とIME

### 4.1 `windowhost` を製品で使える境界にする

作成・表示・フォーカス要求、親子窓、閉鎖要求の保留・応答、論理内容サイズとバッキングの通知をC APIの最小範囲にする。`NSApplication` とイベントループ、ウィンドウに組み込むAppKitビュー、製品コマンドと確認シートはホストが扱う。借用したネイティブハンドルの有効期間、UIスレッド、コールバック中と閉鎖中の操作、親を閉じたときの子の順序をC APIと試験で明記する。単一画面で表示倍率を切り替え、論理座標とバッキングの寸法、描画、入力の対応を照合する。 [既存のAppKit窓の境界](../../apps/desktop/src/appearance/NativeAppKitWindow.h) · [窓管理ライブラリの初期コピーと接続試験](../development/post-juce-local-libraries-2026-12-06.md)

1. 最初は `Meter Study.pro` の浮動Synth Statusを使い、`NativeFloatingPalette` と既存本文の接点に `libwindowhost` のアダプターを置く。ドックからの分離、親の最小化・復元、前面切替、閉鎖後の戻り先、配置保存と別起動を照合する。借用ビューには既存の描画と入力を載せ、再生・Stop・Resetの値と文書バイト列を基準と比べる。 [Synth Statusの製品比較手順](../development/macos-juce-retirement-native-synth-palette-2026-12-04.md)
2. 次に浮動Propertiesと浮動Project Treeで、親子の前後関係、シート、フォーカス復帰、二つの文書の切替を照合する。ウィンドウ枠・最小サイズ・フルスクリーン・再配置などは製品の実際の要求に沿って追加する。
3. 主窓を置き換える前に、OSのネイティブ窓と作業領域内の子文書の責務を定める。後者の整列・最大化・最小化とアクティブ文書は製品の作業領域が管理する。プラグイン提供ビューは別の受入単位として、既存のインスタンス・音声・編集状態を照合する。

`libwindowhost` の作業用コピーを独立試験に接続し、Producerの浮動窓への試行に使う。Win32など第2バックエンドで二窓と閉鎖・倍率通知を確認した後に、共通API／ABIの初回安定版を判断する。位置指定や前面化などは提供可否を照会できる形にする。Windows／Linuxの製品移植は別に進め、macOSの切替は使用したバックエンドで判定する。 [窓管理ライブラリの工程](macos-native-services-extraction-plan.md#3-窓管理ライブラリの工程)

### 4.2 `libimebridge` はカスタム編集ビューで採用する

現行の製品の編集欄を棚卸しした。名前・Script Source・数値の編集はAppKitのフィールドエディターまたは `NSTextView` が担っているため、段階3の製品接続は保留。 [編集欄の棚卸しと試験範囲](../development/post-juce-ime-input-inventory-2026-12-06.md)

`NSTextField` や `NSTextView` が編集とIMEを担う経路は現行の動作を基準にする。製品が描画・選択・文字列を管理するカスタム編集ビューを棚卸しし、対象が確定したら一行の名前欄相当から接続する。Output Statusの改名を日英入力・取消し・Tabの比較ケースに使える。候補欄がネイティブのままなら、日本語IMEを含む接続試験を更新し、実際にカスタム編集が必要になった画面で採用する。 [テキスト欄のAppKit実装](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm) · [Output Statusの受入](../development/macos-juce-retirement-output-rename-2026-12-03.md)

文書バッファに対するUTF-8の位置・選択・リビジョン、未確定文字列の表示と確定時の編集単位、候補位置の計算をアダプターで接続する。日本語IMEで未確定・確定・取消し、絵文字を挟む選択、Undoの単位を確認する。別文書・別窓・メニュー・シートへの切替後は遅延コミットが元の対象へ届かないこと、同じ欄で移動・拡縮・スクロール・倍率変更を行うと候補位置が追従することを確認する。

## 5. 保持型UIの設計と製品導入

類似ライブラリの比較、初回に必要な機能、採用予定ライブラリとの接続契約、退役中に進められる試験を設計補足にまとめる。 [保持型UIの設計補足とライブラリ調査](macos-retained-ui-design-notes.md)

クラシック外観は `libuicomponents` の独立ターゲット `uicomponents::classic` として再利用する。退役中の独立試作では **Dock Tree** に固定版を接続し、通常ボタンの1×／2×の画素と操作を受け入れた。 [外観の採用判断](../decisions/0008-uicomponents-classic-appearance.md) · [固定版の受入記録](../development/retained-ui-uicomponents-classic-acceptance-2026-12-05.md)

汎用UI部品は退役中に独立試作し、製品では行メニューの受入後に基本部品一箇所から置き換える。コアと部品集の切り分け、コンボ・ツールバー・Treeへ広げる順序は部品ライブラリの計画にまとめる。 [汎用UI部品を独立Cライブラリにする計画](macos-ui-components-library-plan.md)

### 5.1 レイアウト・描画・OSとの接点

保持型UIのCコアは、部品IDと親子関係、部品の表示・有効状態、フォーカスとポインター捕捉、ポップアップ階層、クリップ、描画順を持つ。描画・ヒット判定・アクセシビリティの元になる配置は同じフレームから取得する。文書の選択・履歴・コマンドの可否は製品が所有し、保持型UIには表示状態と操作の通知を渡す。画面が閉じたり起点の部品が消えたりした場合は、従属するメニューと入力捕捉を解除する。

製品で共用する保持型UIコアの導入先は、作業用コピーの `uicomponents::core` とする。現行の公開APIが扱う部品ツリー・クリップ・フォーカスを使い、行メニューに必要なポップアップ階層、入力捕捉、同じフレームからの描画とAXは、まず独立試作の再現ケースを使って不足分を確認し、必要な分をコピーに実装する。Producer側はコマンドモデル、レイアウト・描画とAppKitの接続を持つ。通常の内容、窓内オーバーレイ、親子メニューの順で表示し、同じ順序の手前からヒット判定する。背後への誤入力、起点の消滅、製品の項目数と階層を独立試作で通してから製品へ接続する。 [部品とコアの境界](macos-ui-components-library-plan.md#2-別リポジトリの境界)

Clayはレイアウトアダプターに置き、論理単位の入力から部品IDごとの矩形を返す。初期導入はメニューと一般的な列・行の配置で使う。波形・ピアノロール・Timelineなど、ズームや編集位置に固有の配置は既存計算から矩形・描画命令を渡せるようにする。汎用レイアウトの追加は、その画面で必要になった時点で選ぶ。 [Clayと保持型UIの実装](../../apps/retained-ui-prototype/README.md) · [既存C版のClay比較](../development/c-prototype-clay-2026-11-28.md)

描画アダプターは配置済みの描画命令と文字の測定を扱う。最初の製品バックエンドはReskiaとし、Cコアを記録用バックエンドでも通す。文字の測定・組版・描画の契約には論理サイズ、クリップ、日英のフォントや文字幅を含める。将来はReskiaのアダプターを差し替え、配置・重ね順・ヒット判定・フォーカスを同じケースで比較できるようにする。OSメニュー、ファイルパネル、入力欄などのネイティブビューはホストが提示し、カスタム面のレイヤーと入力をどの時点で受け渡すかを定義する。

### 5.2 最初の製品画面はProject Treeの行メニュー

独立試作では、既存の比較記録のSegment7件で `Sort Tree` のファイル名順・サイズ順を英語ドックと日本語浮動に接続した。並べ替え後の行とフォーカス、行を置き換えた後の旧AX操作の失効、別プロセスでの試作設定の復元を確認済み。親メニュー全体とコンパクトな描画を追加し、実際のmacOSメニューへの切替と浮動窓の閉鎖確認を照合した。製品側では次の手順で既存コマンドとの接続を検証する。 [並べ替えと設定の検証記録](../development/retained-ui-sort-and-settings-2026-12-05.md) · [メニューと実窓の照合結果](../development/retained-ui-project-menu-and-native-operations-2026-12-05.md)

1. `Windows Focus Baseline.pro` で `ProjectTree::openContextMenu` に届く右クリック／Shift＋F10を基準採取する。ドックの行メニューから既存の項目モデルとコマンドを渡し、`Sort Tree` 親子の配置・描画・入力を切り替える。親子をEscで順に閉じる、無効項目を実行しない、確定後に正しい行とフォーカスが残ることを確認する。 [Project Treeの製品受入](../development/macos-juce-retirement-project-tree-menus-2026-12-03.md) · [現行の入口](../../apps/desktop/src/Main.cpp)
2. **メニュー幅の差を受入までに説明する。** 12月3日記録に対する独立試作の差は、英語の親・子が各 +2 pt、日本語の親が −4 pt、子が −11 pt。退役完了候補と同じ素材・言語・倍率・アンカーで、最長ラベル、丸め前の計測値、余白、最小幅、画面端の制約を記録する。1×／2×でメニュー画像を採取し、右開きから左反転する境界ではクリップ・ヒット先・AX矩形も合わせて照合する。±12 ptは独立試作の暫定条件として扱い、製品では残す差の根拠と操作への影響を記録する。 [既存の寸法比較](../development/retained-ui-project-menu-and-native-operations-2026-12-05.md#1-project-treeのメニュー)
3. 窓内の別の見出しとmacOSの実メニューへ切り替え、旧メニューの表示と入力捕捉が解除されること、描画失敗後も次の再描画で復旧することを確認する。浮動Project Treeへ広げたら、ホスト間の座標とフォーカスを再確認する。**VoiceOverは英語ドックと日本語浮動で実際に操作する。** 項目・選択中の並べ替え・無効状態の読み上げ、子を展開して別の項目を確定する操作、EscとmacOSメニューへの切替後の復帰を記録する。VoiceOverカーソルとキー入力のフォーカスをそれぞれ確認する。 [macOSメニューへの切替](../development/macos-juce-retirement-menu-dismissal-2026-12-04.md) · [前回のAX確認範囲](../development/retained-ui-project-menu-and-native-operations-2026-12-05.md#2-macosメニューと浮動treeの確認シート)

初回リリースの保持型UIは、この行メニューで製品の通常入口、既存コマンド、実機での比較を通過した時点を一区切りとする。画面全体の再構築は、共有できる部品と受入済みの操作が増えた順に判断する。

署名済みの標準Releaseで英語ドックと日本語浮動のVoiceOverを確認した。無効項目と並べ替えのチェックを字幕とAXで照合し、子の確定、Esc、macOSのFileメニューとTreeへのキーフォーカス復帰を実行した。 [試験記録](../development/post-juce-voiceover-pinned-release-2026-12-06.md#project-treeの行メニュー)

### 5.3 共用部品への展開と配布

最初の部品はSettingsの `Workspace Toolbar` チェックボックス1個。設定値の正本を既存の製品設定に置き、1×／2×の外観、クリック・Tab／Space・AX、変更通知の回数、確定・取消し、別起動の復元を比較する。次に共通メニュー・一覧・Propertiesで移行する代表画面を各一箇所決め、操作と保存の受入条件を対応づけて一件ずつ着手する。Timeline・主窓に展開する場合は共用の外枠やメニューから始め、専用描画とリアルタイム更新は第6節の比較を使う。段階5の配布候補には、受入対象を明記し、未着手の画面を後続案件として記録する。 [チェックボックスの独立受入](../development/retained-ui-uicomponents-checkbox-acceptance-2026-12-05.md) · [部品の展開順](macos-ui-components-library-plan.md#3-移す順番と部品ごとの受入)

代表候補はSettingsのKeyboard Shortcutsにある列見出しメニューとコマンド一覧、およびFile PropertiesのCacheページ。見出しメニューではEscと列幅の反映、コマンド一覧ではスクロール・キーでの選択・セルのAX、Cacheではチェックの状態と文書や表示対象の切替を照合する。各入口で変更前の値と操作を採取してから着手する。 [Settings](../../apps/desktop/src/appearance/NativeSettingsWindow_mac.mm) · [File Properties](../../apps/desktop/src/editors/NativeFileProperties_mac.mm)

## 6. 変更単位と統合受入

物理画面間の移動、音響録音と聴取、物理MIDI送受信は、本計画の実装・検証・完了判定の対象外とする。過去の検証記録で実機追試としていた3項目にも、この受入範囲を適用する。

1. **基準を採る。** 各変更に一つの通常入口と比較素材を決める。退役完了候補と直前の受入済み候補を必要に応じて使い、候補ごとに素材の新しい作業コピーを用意する。操作、OS、言語、窓幅と表示倍率をそろえる。未採取の比較値は該当入口の着手時に集める。 [外部ディスクの開発手順](../development/external-storage.md)
2. **入口ごとに変更する。** 自作Cライブラリは第7節の作業用コピーから静的にビルドする。Clay、Reskiaは既存の固定方法を使う。必要なライブラリ側の差分と製品アダプターを同じ単位で検証する。CMake 3.24以上を使い、最初の `libfileclipboard` 接続時に `macos-debug`／`macos-release` と `PRODUCER_BUILD_DESKTOP=OFF` の構成を確認する。 [通常ビルドの手順](../development/building.md) · [共通CMakeヘルパー](../../cmake/ProducerLocalLibraries.cmake)
3. **合否を記録する。** 変更に関係するCTestと製品の通常入口を実行し、保存と非同期完了では正常・取消し・異常を照合する。ライブラリ単体、独立試作、製品、機器を使う試験の結果を記録する。受入した版は `docs/development/` にProducerのコミット、ライブラリのスナップショットとSHA-256、候補・素材・操作・結果を結び付ける。関連する回帰が残る入口は展開を止め、直前に受入済みのソースと配布候補で再現を試す。適用されない条件や機材待ちは理由と再試験条件を記録し、影響を受けない作業を進める。

- GUIでは日英、900／1280 ptと問題が起きた狭幅、単一画面での1×／2×、ドック・浮動・モーダルを変更範囲に沿って選ぶ。重ね順・文字・クリック位置と、決定・取消し・フォーカス・AXを同じケースで比べる。
- 主窓・共用サーフェス・Timelineに広げた候補は、退役時と同じ横・縦の入力列で可視更新p95、描画／提示時間、反映数、更新領域、再生中の音声欠落を比べる。音声に影響する変更では固定範囲WAVとCore Audioのコールバックを記録する。 [Timelineの比較手順](../development/macos-juce-retirement-horizontal-native-position-2026-12-03.md#横縦の入力から画面まで)
- 段階5の完了は、同じソースから構成したクリーンな標準Release、全CTest、署名済みの新規展開候補で判定する。今回の対象画面の操作と保存・別起動、前面切替、メニューとIME、再生回帰を照合する。コンパイル依存・リンク・シンボル・同梱物のJUCE GUI監査を再実行し、自作ライブラリはリンク入力が `.a` で動的依存には現れないことを確認する。採用した設計は `docs/architecture/` と `docs/decisions/` に反映し、受入に使ったソース一式を第7節の引継ぎへ渡す。 [退役完了候補の監査](../development/macos-juce-retirement-release-2026-12-06.md#gui依存の監査) · [監査スクリプト](../../tools/audit-macos-desktop-rendering.py)

単一文書保存の変更を含むソースからクリーンな標準Releaseを再構成した。署名済みの同一展開候補で、設定、浮動窓、File Properties、IME、VoiceOver、再生中の横縦Timelineを再試験した。製品・独立接続・保持型UIのCTestとバイナリ監査も照合した。 [同一候補の統合受入](../development/post-juce-final-acceptance-2026-12-06.md)

## 7. 自作Cライブラリの統合作業

### 作業用コピーと静的リンク

`local/integration-libraries/<リポジトリ名>/` に、CMake設定、公開ヘッダー、実装、テスト、例、ライセンス文書など、6つの元リポジトリの追跡ファイルを展開する。コピー元は隣の各チェックアウト。開始時の版は下表のコミットとし、作業中はこのコピーを編集する。Producerの `/local/` はGitの除外対象。各コピーは通常のディレクトリで、独自の `.git` は持たない。CMake生成物、テスト結果、再現用のアーカイブは指定の外部ディスクに置く。 [方式の採用記録](../decisions/0009-local-c-library-integration.md) · [コピーと試験の記録](../development/post-juce-local-libraries-2026-12-06.md)

| 作業用コピーのディレクトリ名 | 初期コミット | リンクするCMakeターゲット |
| --- | --- | --- |
| `libatomicwrite` | `4734689a52a70d4824df1109a0f5e381080f875f` | `atomicwrite::atomicwrite` |
| `libfileclipboard` | `cbb2fa12be78a90756aecb93ad93a07c3f07675c` | `fileclipboard::fileclipboard` |
| `libfiledialogbridge` | `ca2bfdd4f68456f46bd47460666d4f96877b86b6` | `filedialogbridge::filedialogbridge` |
| `libimebridge` | `eed49fa980e21a4604a76cb749114c06b9e24744` | `imebridge::imebridge` |
| `libuicomponents` | `879210d7ca1afee7ed56f204c4bf31a8fdd02868` | `uicomponents::core`、`uicomponents::widgets`、`uicomponents::classic` |
| `libwindowhost` | `715fbd7a3bcc98846324550fcf8963c4aa4fd43a` | `windowhost::windowhost` |

`apps/library-connection-tests`、`apps/retained-ui-prototype` のmacOS標準デモ、`apps/desktop` は、共通のCMakeヘルパーで必要なソースを `add_subdirectory` に渡し、公開ターゲットを静的リンクする。ライブラリ単体のCTestとインストール済みパッケージのconsumer試験は単体ビルドで実行できる。既存のReskiaは描画の比較基準として、Clayはレイアウトの依存としてそれぞれの固定方法を使う。 [共通CMakeヘルパー](../../cmake/ProducerLocalLibraries.cmake)

配布候補の再構成には、次の確定コミットから展開したソースを使う。統合中の履歴は上表の初期コミットで照合できる。変更した2件は当初、各元リポジトリの `codex/producer-post-juce-integration` ブランチへ反映した。受入時の6ライブラリのソース一式も保管した。 [配布候補とソース一式](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-06/post-juce-integration-release.RxJNnPko/>)

| ライブラリ | 確定コミット |
| --- | --- |
| `libatomicwrite` | `4734689a52a70d4824df1109a0f5e381080f875f` |
| `libfileclipboard` | `cbb2fa12be78a90756aecb93ad93a07c3f07675c` |
| `libfiledialogbridge` | `ca2bfdd4f68456f46bd47460666d4f96877b86b6` |
| `libimebridge` | `eed49fa980e21a4604a76cb749114c06b9e24744` |
| `libuicomponents` | `5f1483228c6c85236558a02d70ed90eb87dcb0e4` |
| `libwindowhost` | `4d41607ed419547026135a2b1047758188fa792c` |

標準構成では、Producerと同じ親ディレクトリに置いたGitリポジトリから、CMakeが必要な確定コミットを `git archive` で `deps/sources/<ライブラリ>/<コミット>/` に展開する。別の場所に復元したGitリポジトリを使うには `PRODUCER_C_LIBRARY_REPOSITORIES_DIR` にその親を指定する。`libwindowhost` と `libuicomponents` の確定ブランチは前掲の保管先のGit bundleから復元できる。作業用コピーまたは保管済みのソース一式を使う構成には `PRODUCER_LOCAL_LIBRARIES_DIR` を指定する。 [構成と固定コミット](../../cmake/ProducerLocalLibraries.cmake)

```sh
branch=refs/heads/codex/producer-post-juce-integration
git -C "$library_repository" fetch "$library_bundle" "$branch:$branch"
```

### 統合中の変更と検証

1. ライブラリに必要な機能が見つかったら、コピーのCMake設定、API、実装、単体試験をその場で変更し、Producerの呼び出し元と一緒に検証する。変更の目的と受入ケースは段階の作業記録に残す。従来の依頼0001〜0003は過去の外観比較と受入の資料として参照する。 [依頼と受入の履歴](../issues/README.md)
2. 窓・IME・パネルは独立接続試験で借用と破棄、コールバック、取消しを照合する。部品と保持型UIは独立試作で描画・入力・AXを照合する。段階ごとに製品の通常入口で退役完了候補と比較する。公開APIが変わった場合は、所有権、スレッド、イベント順、最小の呼び出し例をコピー側にも記録する。 [OS機能の計画](macos-native-services-extraction-plan.md) · [汎用部品の計画](macos-ui-components-library-plan.md)
3. 各受入時に、使ったコピーのソース一式を保存する。Producerのコミット、初期コミット、スナップショットの保存先とSHA-256、構成、試験結果と未確認の条件を対応づける。途中の検証には外部作業ディスクの `scratch/`、完了した検証資料にはアーカイブ用ディスクを使う。組み合わせの再現や巻戻しは、該当スナップショットを別の作業環境へ復元して行う。 [外部ディスクの開発手順](../development/external-storage.md)

### 計画完了後に元リポジトリへ反映する

1. 段階5の製品受入で使ったソースを確定する。各ライブラリで初期コミットと受入済みコピーを比較し、更新・追加・意図した削除を洗い出す。CMake生成物とProducer固有の試験結果はProducer側に置く。
2. 各元リポジトリの専用ブランチまたはworktreeで、変更対象のファイルを上書きコピーし、追加・削除も差分どおり反映する。元リポジトリが進んでいれば、初期コミットからの両側の差分を照合して統合する。元の作業ツリーにある未コミットの変更は別の作業環境に残す。
3. 元リポジトリで単体ビルド、CTest、パッケージの利用試験を行い、ライブラリごとにコミットする。検証済みの変更を `main` へ統合してGitHubへ反映し、不要な統合済みブランチをローカルとGitHubの両方から削除する。Producerは `main` に含まれる確定コミットから静的ライブラリをクリーンビルドし、独立接続と製品回帰を再実行する。統合期間のコピーは照合記録とともに保管する。 [統合とブランチ整理](desktop-c-platform-libraries-plan.md#元リポジトリのmainへ統合する手順)

変更した `libwindowhost` と `libuicomponents` は元リポジトリの確定ブランチへ反映した。確定ソース一式を保管し、標準構成を上表の固定コミットに切り替えた。クリーンビルドした候補で、製品160件、独立接続8件、保持型UIデモ6件のCTestと統合受入を確認した。 [元リポジトリへの反映と保管](../development/post-juce-integration-release-2026-12-06.md#バイナリ監査とソース) · [確定版の受入記録](../development/post-juce-final-acceptance-2026-12-06.md)
