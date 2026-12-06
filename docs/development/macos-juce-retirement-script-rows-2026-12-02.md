# ScriptのRoutines・VariablesとMessage Windowの描画退役

2026-12-02（日本時間）。Script DesignerのRoutines行とVariablesのName／Valueセル、Message Windowの行・背景・見出し・Clearを、標準Releaseの直接Reskia描画とAppKit提示へ移した。各一覧は表示範囲の行を描き、スクロールバーの表示は共用部品を使う。既存モデルが選択、表示位置、キーボード入力、AX、Routine実行と変数更新を扱う。ModelessのMessage Windowは選択・自動追従、512件の上限、閉じたときの消去とフォーカス復帰を引き継ぐ。[一覧の表示](../../apps/desktop/src/editors/ScriptRows.h) · [Script Designer](../../apps/desktop/src/editors/ScriptEditor.cpp) · [Message Window](../../apps/desktop/src/editors/ScriptMessageWindow.cpp)

## 候補と素材

新規展開したarm64実行ファイルのSHA-256は `b955a4a321fa6b390297f051895919327888ccfa57a858fc7b72dbee02d2c516`、署名済みZIPは `aa3d571a4dc0cb6acdcfb337f8f14bd6d292ac5f53b529b82a8f2d59dde3483a`。展開先のコード署名を照合し、ReleaseのCTestは標準160件、比較構成159件が通過した。画面と保存の比較には `0c1ea3b5…` を使用した。[候補とハッシュ](../../local/juce-retirement-dec01/script-rows-candidate.HdBFfY/sha256) · [標準CTest](../../local/juce-retirement-dec01/script-rows-candidate.HdBFfY/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/script-rows-candidate.HdBFfY/compat-ctest.log) · [前回候補](macos-juce-retirement-script-designer-2026-12-02.md)

受入証拠923ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリのコード署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-script-rows-2026-12-02.tsv)

`Script Audition Proof.pro` の検証コピーで、`Scene Controller.spp` のSourceにScript変数とRoutineを32件ずつ追加した。`ZZSweep32` は `Extended routine 32 日本` を通知する。元の4変数、7 Routine、Project、Segment、DLS素材を使用した。独立RIFF検査で変更は `scsr` に限られ、拡張SPPのSHA-256は `dc2c3c1fce0bcb15983faae9f6a2f1831fc96cbffed92e000a89b9af56a91a5f` だった。[試験素材とハッシュ](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/baseline-en2/input.sha256) · [拡張前後のRIFF](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/fixture-riff.txt)

## 行選択・スクロールと復旧

InitializeでCountを `<Empty>` から7にした。仮入力99を取り消し、17を確定した。Variablesの `ZZValue32` を末尾で選び、Returnで変数フォームを開いて取り消した。Routinesの末尾で `ZZSweep32` を選び、Returnで呼び出した。先頭へ戻ってStartSceneをCtrl＋Rで呼び、Countが22になった。MissingAliasの失敗後も値は22のままで、後続のCheckSceneを呼び出せた。[比較手順](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/rows.py)

Message Windowの縦スクロールでInitialize、`Extended routine 32 日本`、`Scene 日本 22`、MissingAliasの診断と、末尾のCheckScene通知を確認した。先頭行を選択し、Clearで空にした。Command＋Wで閉じ、RoutinesのAXフォーカスへ戻った。前後のProject素材は全バイト一致した。[日本語の一覧先頭](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/verified-ja/messages-top.ax) · [Clear後](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/verified-ja/messages-cleared.png) · [フォーカス](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/verified-ja/after-message-close.focused)

英語1280 pt・日本語900 ptの1×／2×で、比較対象のAX上の行位置と状態が先行候補と一致した。行の文字周辺に画素差があり、代表の選択行で文字から離れた背景は一致した。Message Window専用の `--snapshot-script-messages` で、Clear、選択行、未対応Routineの診断と後続通知を含む領域を画面と比較した。同じ表示状態の診断PNGとの差は最大RGB 2階調だった。[英語のAX・画素・診断](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/verified-english-pixels-ax.txt) · [日本語のAX・画素](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/verified-japanese-pixels-ax.txt) · [日本語の診断比較](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/japanese-diagnostic-match.txt)

4面の初回作成失敗ではAppKitの状態表示、2×から1×への再作成失敗では直前のReskiaフレームの保持を確認した。同じ試験で親画面も失敗させ、復旧後に行選択、Routineと変数の操作、Message WindowのClearを照合した。旧背景・セルの6描画名は標準バイナリに含まれず、直接描画シンボルを確認した。[初回失敗](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/verified-initial/runtime.log) · [倍率変更の失敗](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/verified-resize/runtime.log) · [標準バイナリ](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/standard-binary-routes.txt)

## 構文診断、保存と再生

Sourceの3行目を `Count =` にすると一覧が空になり、Initializeが無効になった。Message Windowに `Line 3: Expected an expression` が出た。Clear後に `Count = 11` に修正すると一覧が戻り、UndoとRedoで無効と有効の状態を往復した。保存SPPのSHA-256は `4552575cfb0282967b87cc46523c3860529d27f8a147a24230aa2c8b218d04ab` で先行候補と全バイト一致し、独立RIFF検査で `scsr` の初期値だけが変わった。別起動でInitializeするとCountは11になった。[構文エラーの画面](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/syntax-accepted-candidate/syntax-diagnostics.png) · [保存RIFF](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/syntax-riff.log) · [別起動](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/syntax-accepted-candidate-reopened/syntax-reopened-initialized.ax)

StartSceneの手動呼出しは、日英とサーフェス復旧後に48 kHzのCore Audio callbackでDLS出力を確認した。Script Trackも同じ候補で再演奏し、3回の配送、意図したエラー1件の後の `Track verified 8`、DLS 36,000フレームと自然停止を照合した。配送とルーティングの欠落、描画期限超過、外部callback欠落は0件だった。スピーカー出力の録音・聴取と物理画面間の倍率移動は最終候補の確認項目として引き継ぐ。[手動呼出し](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/accepted-en/playback.json) · [Script Track再演奏](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/track-changed.log)

先行候補と範囲WAV 2本が全バイト一致した。Script Trackのtick 0〜512は `1c72befdc77d08857b74d0e57fefd38846cbeb85362e105547f6bfbbb40f89f8`、構文修復後のProjectのtick 0〜3072は `076f117806360a772787cab0bb6d13306fc8a2911fde04a48ff3f783a694e6bf` だった。[Script Track WAV](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/track-changed-direct/audio/mix.wav) · [構文修復後のWAV](../../local/juce-retirement-dec01/script-rows-proof.Xqwn3X/syntax-wav.log)

## 次の比較基準

段階3の文書固有面では `BandProject.pro` の `Standalone Band.bnp` を開き、PChannelの行・セル、ミキサー、DLSキー範囲と親画面の残る描画を移す。狭い埋め込みBandの表示、無効のPChannel 2とRoomを割り当てた10、列幅とスクロール、ミキサー操作、保存と別起動、親Segmentの再演奏を比較する。両方の作業コピーを外部作業ディスクに用意し、資料のSHA-256と照合した。Scriptの右クリックメニューとツールチップには共用の短命ビューの経路が残る。[Bandの表見出しと比較素材](macos-juce-retirement-document-table-headings-2026-11-30.md#候補と素材) · [独立と埋め込みBandの操作記録](reconstruction-gui-band-editor-2026-11-12.md) · [作業コピーのハッシュ](../../local/juce-retirement-dec01/band-designer-proof.xPEwQK/materials.sha256)
