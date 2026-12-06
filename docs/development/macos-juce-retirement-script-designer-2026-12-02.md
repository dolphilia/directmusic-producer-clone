# Script Designerの親画面とSource入力の描画退役

2026-12-02（日本時間）。標準のScript SourceをAppKitの複数行入力に切り替えた。試作を選んでいた `PRODUCER_NATIVE_SCRIPT_SOURCE` と標準構成のJUCE TextEditor経路を外した。AppKitの入力が持つ選択、キャレット、スクロール、IMEとAXを使用し、確定値と履歴は既存のScript文書に接続する。Sourceは子文書のpeer内に収め、親が表示される範囲でクリップする。Reskia面はSource・Routines・Variablesの見出し、状態と親画面のボタンを描く。比較構成は従来のSourceと親画面を使う。[Script Designer](../../apps/desktop/src/editors/ScriptEditor.cpp) · [AppKit入力](../../apps/desktop/src/appearance/ScriptSourceInput_mac.mm)

## 候補と素材

標準候補の新規展開済みarm64実行ファイルのSHA-256は `0c1ea3b553b8ccee7859cd3885f5349a8b97ca6ae5312d267889ef618653f5af`、署名済みZIPは `d43106fc8b1db62bc81c2f539bb6dec6eb147e6209376e490bd2850434090dde`。展開先のコード署名を検証し、標準ReleaseのCTest 160件と比較構成159件が通過した。比較は `90bfd7a4…` で試作のAppKit入力を有効にした。同じ候補の標準設定も開始時の比較画面に記録した。[候補とハッシュ](../../local/juce-retirement-dec01/script-designer-candidate.67feE5/sha256) · [標準CTest](../../local/juce-retirement-dec01/script-designer-candidate.67feE5/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/script-designer-candidate.67feE5/compat-ctest.log) · [比較基準](macos-juce-retirement-container-designer-2026-12-02.md#次の比較基準)

標準の実行ファイルで親画面のReskia描画シンボルを確認した。旧 `SourceEditor` のシンボルと試験用環境変数の文字列は各0件だった。証拠1,392ファイルと標準候補132ファイルをCT2000X8に複製し、全ファイルのSHA-256と展開アプリの署名を照合した。[バイナリの確認](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/source-binary-route.txt) · [保管台帳](../../local/external-storage/juce-retirement-script-designer-2026-12-02.tsv)

| 入力 | SHA-256 |
| --- | --- |
| `Script Audition Proof.pro` | `4d26f934db3065735cf100513595caa786076902577493dacbc834d59406927f` |
| `Scene Controller.spp` | `ca9fa9f6c8042408c51016bf37ff3dee65f3fad5974bf51a3d2ad70fd27e4483` |
| `Scene Arrangement.sgp` | `e478764a845350c17825f9cde9f1744ca516ea7cf96e88755455427d91dd072d` |
| `Scene PCM.dlp` | `5fa48f1746a0575846a969d5a020d979102112289e4b54b1bbef78e9b746a741` |

## 親画面と操作

TreeからScriptを開き、InitializeでCountを7にした。Set Variableで仮入力99を取り消し、17を確定した。StartSceneを呼ぶとCountは22になり、48 kHzのCore Audio callbackでDLS発音を確認した。Refresh後も実行中の変数を保持した。Containerを開くと背後のScript Sourceの入力欄はAXから外れ、TreeでScriptに戻るとSourceを表示した。Script PropertiesとMessage Windowの往復の前後で、素材の各SHA-256は一致した。[操作手順](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/pane.py)

英語1280 ptと日本語900 ptの1×／2×で、Sourceの表示領域、操作ボタン、見出しと `VBScript • Initialized` のAX・座標を比較した。日英の診断PNGにSource本文、見出し、状態と操作ボタンを記録した。親画面の初回描画失敗から復旧し、2×から1×への再作成失敗時に直前のReskiaフレームを保持するログを確認した。両試験でVariable、RoutineとContainerへの入口を再実行した。[英語の画素とAX](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-english-pixels-ax.txt) · [日本語の画素とAX](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-japanese-pixels-ax.txt) · [初回失敗ログ](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-initial/runtime.log) · [倍率変更の失敗ログ](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-resize/runtime.log)

## Sourceの保存とHelp

長いコメント行を横スクロールして、行頭と行末を往復した。末尾8文字を選択してコピー・貼り付けし、日本語IMEで「日本語」を変換して一度Escで取り消し、改めて確定した。IME取消し前後の内容、Undo、右クリックメニューからのRedo、保存と別起動を照合した。変更後のSPPは先行候補と全バイト一致し、独立RIFF検査で変更は `scsr` に限られた。[Sourceの検証](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-source-riff.txt)

外部Sourceの素材は元のSPPの `scsr` を `LIST DMRF` に差し替え、元の本文を `Scene Source.vbs` に置いた。読み取り専用の画面、Use Inline Sourceの取消し・確定、保存・Undoを照合した。先行候補と保存SPPが全バイト一致し、独立RIFF検査で参照を本文へ置き換えた箇所以外に差がなかった。[外部Sourceと保存RIFF](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/external-riff.txt)

移行候補 `d102e3f6…` のF1試験で、Helpのタブ追加時にネイティブ描画の初期化が済んでおらず、アプリが終了する問題を確認した。Helpのタブを、最初のタブを追加する前に共用Reskia面へ接続した。[失敗時のスタック](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/help-before-fix-crash.txt) · [Helpの初期化](../../apps/desktop/src/appearance/HelpWindow.cpp#L118)

最終候補で未保存のコメントからF1を押し、Contents、Index、Searchを持つHelpを開いた。Help表示中もディスクのSPPは元のバイトを保持した。Command＋Wで閉じるとSourceへAXフォーカスが戻り、コメントが残っていた。Command＋SでSPPに保存した。[Helpの画面](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/help-final-direct/edit/help.png) · [戻ったフォーカス](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/help-final-direct/edit/restored-focus.txt) · [保存したSPP](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/help-final-direct/edit/final.spp)

## Core Audioと範囲WAV

StartSceneの手動呼出しは48 kHzのCore Audio callbackでDLS発音を確認した。別起動の `Timed Event Proof.pro` でScript Trackを再生し、3回の呼出し、意図した1件のエラー、tick 768の `Track verified 8`、DLS 36,000フレームと自然停止を照合した。配送・ルーティング・callbackの欠落と描画期限の超過は0件だった。[手動呼出し](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-en/routine-playback.json) · [Script Trackの再演奏](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/track-candidate.log)

Script Trackのtick 0〜512のWAVは `1c72befdc77d08857b74d0e57fefd38846cbeb85362e105547f6bfbbb40f89f8`、編集・保存したScriptを開いたProjectのtick 0〜3072のWAVは `076f117806360a772787cab0bb6d13306fc8a2911fde04a48ff3f783a694e6bf`。ともに先行候補と全バイト一致した。スピーカーからの録音・聴取と物理画面間の倍率変更は最終候補での確認項目として引き継ぐ。[Script TrackのWAV](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/track-candidate-direct/audio/mix.wav) · [編集後の範囲WAV](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/range-edited.log)

## 次の比較基準

`Scene Controller.spp` のInitialize後は、未対応のUnsupportedを含む7件のRoutine、Countなどの4変数を表示する。StartScene実行後のMessage Windowには発行元とRoutineを含む4行が並び、最後の行は `Scene 日本 22` になる。この候補をRoutines・Variablesの行とセル、Script Message Windowの行と操作部の比較に使う。行選択、診断、縦横スクロールとClearは先行統合試験も参照する。[初期化後の画面](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-en/initialized.png) · [Message Windowとメッセージ](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-en/messages-window.png) · [Message WindowのAX](../../local/juce-retirement-dec01/script-designer-proof.W8WKRe/verified-en/messages.ax) · [Message Windowの描画](../../apps/desktop/src/editors/ScriptMessageWindow.cpp) · [先行統合試験](macos-reskia-script-integration-2026-11-29.md#sourceとmessage-windowのスクロール)

## 2026-12-05の独立Script文書

独立方式のScript文書から編集用の埋め込みpeerを外し、Source、Routines、Variables、操作ボタン、状態と見出しをAppKitの同じ子文書へ載せた。Sourceは既存のAppKitテキスト入力を使い、操作ボタンと一覧をAppKitのTab順で結んだ。英語1280 pt・2×と日本語900 pt・1×で別起動したScriptの `activeDocumentHasPeer` は `false`、英語2×の共有方式では `true` だった。初期化直後を先行 `fcf77e9c…` と比較し、英語2×のSource 1,255,136画素、操作と状態58,080画素、Routines 452,620画素、Variables 450,912画素が一致した。[実装](../../apps/desktop/src/editors/ScriptEditor.cpp) · [候補の画素比較](../../local/juce-retirement-dec01/appkit-native-script-designer-proof.NwzywE/direct-designer-pixel-diff.json)

中間候補 `baae60a3…` でSource編集中にF1がヘルプへ届かないことを確認した。AppKit窓がテキスト入力より先に無修飾のF1を処理するよう変更し、ヘルプ閉鎖時の表示判定をAppKitの子文書にも対応させた。候補 `2d6e375e…` の日英で、未保存コメントを保持したままHelpを開き、閉鎖後にSourceへ復帰して保存し、別プロセスで開いた。日本語ではIMEの未確定文字の取消しと初回描画失敗後の復旧も確認した。日英・共有の保存SPPは全バイト一致し、SHA-256は `aa5ff8945bf5db005f5f5c7007bda7f4a25fb6733cfe9bc4511933bacc424143`。独立RIFF検査でコメント追加は `scsr` に限られた。独立方式のCall Routine(s)からF1を開いた場合も、閉鎖後に同じボタンへ戻った。[日英のSourceとHelp](../../local/juce-retirement-dec01/appkit-native-script-designer-proof.NwzywE/) · [中間候補の保管台帳](../../local/external-storage/juce-retirement-native-script-designer-first-candidate-2026-12-05.tsv)

英語2×で独立・共有のルーチン実行とMessage Window、独立文書のProperties・Container、外部Sourceのインライン化・取消しとUndoを照合した。外部Sourceから保存したSPPは先行と全バイト一致した。独立・共有のCore Audioコールバックでは48 kHzでそれぞれ41,832、43,344の非ゼロフレームを記録し、外部コールバック欠落・期限超過・ルーティング欠落は各0件だった。同じ展開候補の両方式でSequenceの縦スクロールは上下ボタンで57→58→57、つまみで57→87.495、Muteは0→1→0に移動した。画像でも両端の矢印とつまみを確認した。[ルーチン試験と音声](../../local/juce-retirement-dec01/appkit-native-script-designer-proof.NwzywE/direct-routine-en2/) · [SequenceとMuteの検査](../../local/juce-retirement-dec01/appkit-native-script-designer-proof.NwzywE/rails/)

共用のAppKitボタンと状態欄が影響する単独Containerを、先行候補と同じ素材で開いた。No Loadsのキー操作、Resolve、保存と別起動を確認し、保存COPとSGPが先行候補と全バイト一致した。[Containerの回帰](../../local/juce-retirement-dec01/appkit-native-script-designer-proof.NwzywE/container/container-matching-en2/)

arm64実行ファイルのSHA-256は `2d6e375ed5843d572fd648e910bd255c8acbc3c10771df447ec936a7f74a371a`、ZIPは `ed412722ddf9aead133d1a84a9efe42b88f8a0d87e2cf9eedf728f0858dacbf8`、実行ファイルの `__text` は `7fae6107596961588de37d7b118064342e672c636f9158c439ac43abd3e6b23a`。標準160件と比較159件のCTestが通過した。製品74オブジェクトのJUCE描画・文字・画像への直接参照、描画140オブジェクトのJUCEヘッダー依存、製品81オブジェクトの旧JUCEコマンド型の直接参照は各0件だった。標準リンクの `juce_graphics` 18入力と `juce_gui_basics` 5入力は段階6cに引き継ぐ。候補268ファイルと資料903ファイルをアーカイブし、ハッシュと展開アプリの署名を確認した。[展開候補と監査](../../local/juce-retirement-dec01/appkit-native-script-designer-help-signed.e5PSjM/) · [保管台帳](../../local/external-storage/juce-retirement-native-script-designer-2026-12-05.tsv)
