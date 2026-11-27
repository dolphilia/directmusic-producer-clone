# G-16 Script通知の履歴とCRLF保存

2026-11-28（日本時間）。G-15で見つかった通知行のアクセシビリティと、CRLFを保存済みのScript Sourceを比較した。現行版はG-14で確保したmacOS arm64 Releaseを使用した。ベースは `a4788270edaf7f785452203846cf51dbb68d2f4c`、製品ソースに含まれるローカル差分は `modules/engine/src/midi_devices.cpp`。今回の作業ツリーのC++製品差分が保管したパッチに一致し、比較用実行ファイルのSHA-256が `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74` であることを確認した。[G-14の比較候補](rust-reconstruction-midi-teardown-2026-11-28.md) · [G-15のLF入力と通知](rust-reconstruction-script-source-2026-11-28.md)

## CRLFの保存と別起動

`Script Audition Proof.pro` を素材の相対配置を保って複製した。`Scene Controller.spp` の `scsr` だけをCRLFにした入力のSHA-256は `29aebeb6c6385897f237b5f35c851035c7010ac3dd2a4261decb8f81f4278d6a`。既存ソースに `CrLfProbe` と `Trace "CRLF 日本 preserved"` を追加したLFのテキストを貼り付けた。現行版ではProject TreeからScriptを開き、Source欄へ貼り付けてSave Fileを選んだ。RustではEdit Source、貼り付け、Apply、File → Save Projectを操作した。保存したSPPの独立したRIFF読み取りで950文字、45組のCRLFを照合した。現行版とRust増分候補のSPPはバイト一致し、SHA-256は `b3875ca5262032e51d05de6137e4d062dda41c0ceaf940a0ad8912a0eb00aea1`。現行版を別起動して `CrLfProbe` を呼び、Message Windowの行の日本語本文を確認した。[作業コピーと入力](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g16-work-path.txt)

Rustの編集欄ではCRLFをLFとして組版し、保存時に元のScriptの改行を引き継ぐ。変更がない場合は混在している改行も元のバイト列を保持する。LFの既存Script、CRLFの既存Script、改行が混在する未変更Scriptを単体試験で照合する。[保存処理](../../apps/rust-prototype/src/gui/script.rs#L385)

クリーンZIPから展開したRust版でも同じ入力SPPから同じ貼り付けと保存を行い、現行版およびRust増分候補とSPPがバイト一致した。アプリを終了し、同じ展開候補を別プロセスで起動すると、保存したProjectとScene Arrangementが復元された。TreeからScriptを開き、追加済みの `CrLfProbe` を選んでCall Routineを実行すると、リストの行から `CRLF 日本 preserved` を読み取れた。[独立したRIFF照合と別起動の記録](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g16-clean-path.txt)

## Message Window

現行版のScript DesignerではMessage Windowを別窓で開き、通知本文を一覧行として読める。Rustの既存の下部パネルに、共通の行選択と縦スクロールバーを適用した。リストと可視行をAccessKitへ公開し、通知本文、選択、フォーカス、エラーの説明を扱う。通知IDは履歴の追加と古い行の削除をまたいで維持する。最新行を表示中は追従し、以前の行を読んでいる間は表示位置を維持する。Clear後のフォーカスは閉じるボタンへ戻す。[履歴と操作](../../apps/rust-prototype/src/gui/script.rs#L35) · [AccessKitのリスト](../../apps/rust-prototype/src/gui.rs#L4022)

macOS 15.8.3の実機で展開候補を起動し、Retina 2倍・幅1280 pt・GPUで照合した。`LogEarly` を8回実行すると可視行は11〜15へ追従し、下矢印が無効になった。上矢印を4回操作すると初回の日本語通知が表示され、フォーカスは無効になった上矢印から閉じるボタンに移った。通知を選び、Endで最終行、Homeで初回の通知にフォーカスが戻った。`MissingAlias` の実行では行29の `Unknown Container alias: Missing` が選択され、AXにエラーの説明が現れた。Clearでリストが空になり、Clearは無効、閉じるボタンがフォーカスされた。Returnでパネルを閉じるとScript DesignerのMessage Windowにフォーカスが戻った。判定は実機の操作とAX本文・選択・フォーカスに基づく。[実機の操作とAX出力](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g16-clean-path.txt)

同じ保存ProjectでMessage Windowを開き、TransportのPlayで384 tickの `Track early 8`、768 tickの `S5 verified 8` を確認した。別の診断実行では同じ展開候補、Project、内蔵スピーカーを使い、48 kHz／512 framesでJUCEとCPALを比較した。両経路とも非ゼロ出力35,439 frames、DLS出力36,000 frames、期限超過とキュー欠落0、停止後のピーク0。CPALのストリームエラーも0だった。[再演奏とCore Audioのログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g16-clean-path.txt)

## 構成・試験・配布候補

固定JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd`、固定GeneralUser GS、Cargo.lockを使用し、ルートの `macos-release` で両版をクリーン構成・ビルドした。CTest 158件、Rust 6件が成功した。比較は今回のケースに固定したG-14のC++ Releaseで行った。S2 Stage、S3 DLS・Wave、S4埋め込み／外部Style、S5 Scene、S6復旧の範囲WAV 6本がすべてバイト一致した。パッケージと展開後の署名を照合した。[構成、ソース差分、署名とWAV比較](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g16-clean-path.txt)

| 配布候補 | SHA-256 |
| --- | --- |
| Producer Rust Prototype.zip | `f25ca723e27bec475ae60ce70262d1c981324ce4cde9d9289df86da6fef205b7` |
| 展開したRust実行ファイル | `7796e4f92f535fc0b00ba099f5750e5f053a65444430b0b71712fd0836289118` |
| 展開したネイティブブリッジ | `a0bca79cb55025fdaad411e89e6694204e38bc85c17797389828d3b32570a94d` |

展開候補、Project、入力、設定、操作記録、ログをCT2000X8へ保管し、192ファイルが作業領域とSHA-256で一致することと、保管先の展開アプリの署名を確認した。[保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g16-archive-path.txt)

## 次の比較

現行版のScript Sourceで全選択して右クリックし、下矢印とReturnでCutを実行すると入力欄が空になり、Command＋Zで元のScriptが復元された。固定JUCEのTextEditorにはCut、Copy、Paste、Delete、Select All、Undo、Redoがある。共通テキスト欄のメニュー、編集欄内のUndo／Redo、無効状態、選択範囲とフォーカスを次のRust候補で照合する。現行版の一時メニューは操作ツールのアクセシビリティ階層から項目名を取得できなかったため、項目名と有効条件は固定JUCEのソースで確認した。[固定JUCEのメニュー項目](../../third_party/JUCE/modules/juce_gui_basics/widgets/juce_TextEditor.cpp#L1521)
