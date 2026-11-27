# G-19 Script Sourceの複数行表示とスクロール

2026-11-28（日本時間）。現行C++版はG-14で確保したmacOS arm64 Releaseを使った。`a4788270edaf7f785452203846cf51dbb68d2f4c` と共用MIDI出力停止の差分を含み、製品の作業差分は保管パッチに一致している。実行ファイルのSHA-256は `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74`。[現行版の候補とパッチ](rust-reconstruction-midi-teardown-2026-11-28.md)

S5の `Script Audition Proof.pro` を参照素材ごと複製し、G-16のCRLF版 `Scene Controller.spp` を使用した。入力SPPのSHA-256は `b3875ca5262032e51d05de6137e4d062dda41c0ceaf940a0ad8912a0eb00aea1`。1280 pt・Retina 2倍の現行版で、Project TreeのScene ControllerからScript DesignerのSourceを開いた。ホイールで末尾へ進み、`CrLfProbe` の `preserved` をダブルクリック選択して `確認済み` に置換した。Save Fileの後にRoutineを実行すると、Message Windowに `CRLF 日本 確認済み` が表示された。[現行版の操作ログと保存物](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g19-script-baseline-path.txt)

RustではEdit Sourceから複数行の等幅表示を開き、別々の縦・横位置を持つ。横スクロールバーは折り返さない行が編集欄を超えると表示する。両軸に共通のクラシックスクロールバーを描画し、矢印、トラック、つまみを同じ部品寸法で判定する。文字組版と編集欄の表示範囲を使い、マウスによる文字・単語選択、キー入力、IME、キャレットをそろえる。表示範囲の外はGPUとCPU両方でクリップする。AccessKitに複数行の入力ノードとスクロール操作を公開した。[Script Sourceと操作](../../apps/rust-prototype/src/gui/script.rs) · [描画のクリッピング](../../apps/rust-prototype/src/drawing.rs)

増分候補のGPU・1280 ptで、ホイールを3ページ送り、縦位置0→347で同じ行を編集・保存した。通知とSPPは現行版に一致した。確認用の長いコメントを末尾に貼ると、キャレットに追従して横位置2,419.091、縦位置364になった。Undoで短い内容に戻ると横バーが消え、Redoで再表示された。縦と横のつまみをドラッグすると位置はそれぞれ0になった。Cancelでコメントを破棄した。横ホイールの操作結果は未確認。[増分試験と実機観測](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g19-clean-path.txt)

## クリーン展開候補の照合

固定JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd`、固定GeneralUser GS、Cargo.lockを使い、ルートの `macos-release` で両版をクリーン構成・ビルドした。CTest 158件、Rustテスト8件が成功した。ZIPを展開して署名を厳格検証し、作業ツリーのRustアプリのソースがビルド入力と一致することを確認した。S2 Stage、S3 DLS・Wave、S4埋め込み／外部Style、S5 Scene、S6復旧の範囲WAV 6本は現行C++ Releaseとバイト一致した。[構成、差分、テストとWAV](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g19-clean-path.txt)

| 配布候補 | SHA-256 |
| --- | --- |
| Producer Rust Prototype.zip | `9fb5a5efe4cffdf6366f8ee6172133d4c708e8f70ef5c671ad7bcd6885d3b494` |
| 展開したRust実行ファイル | `96ecdbb2e6211f5d8134b4dffa1526cc8907bb3b9b8ee897e51bb4b7d2e6311f` |
| 展開したネイティブブリッジ | `f47a55b4d4b0ac1959d639e30582b4ce32a58cac7e594827588ee34a479fd08a` |

macOS 15.8.3 arm64の実機で、展開候補と同一の署名済み起動コピーを1280 pt・Retina 2倍・明示CPUで起動した。縦位置347の下部で `preserved` をダブルクリックし、日本語IMEで `日本語` の欄内変換を確認した。Escを2回押すと元の単語と選択が復帰した。再変換を確定し、入力ソースを戻した後にUndoで再び元の単語を復元した。欄のフォーカスと縦位置347を維持した。OSの独立した候補ウィンドウの位置は継続確認とする。[CPUの操作記録とIMEログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g19-clean-path.txt)

同じ位置に `確認済み` を貼り付け、ApplyとFile → Save Projectを実行した。Call Routineの通知は現行版に一致した。保存SPPのSHA-256は両版とも `809897a35933f924c2bb338e105658ff440448068e36794ce686f16ec1963afa`。独立したRIFF検査で、ソースの変更は1箇所、CRLFは45組、他の文書素材5件は入力とバイト一致した。PROの更新は `Scene Controller.spp` の参照時刻とサイズ（3,432→3,422バイト）に限られ、両版のPROは保存時刻の差を持つ。[保存Projectと独立読取](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g19-clean-path.txt)

同じ設定で引数なしにGPUで別起動し、Project、Script、`CrLfProbe` の通知を復元した。Scene ArrangementのPlayで384 tickの `LogEarly`、768 tickの `LogLate` を確認し、3,072 tick・2.000秒で自然終了した。JUCE 48 kHz／512 framesのCore Audioは非ゼロ35,439 frames、DLS 36,000 frames、期限超過・欠落0、停止後ピーク0だった。[別起動とCore Audioログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g19-clean-path.txt)

G-19の編集・保存・別起動・Routine実行を受け入れた。候補、Project、設定、ログをCT2000X8へ複製し、183ファイルのSHA-256と展開候補の署名を確認した。次はS2の縦型SegmentでExpressionの開始点編集を、同じ現行ReleaseとVSEG-00の入力で比較する。[G-19保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g19-archive-path.txt) · [縦型CCの現行版受入](macos-vertical-segment-04-2026-11-24.md)
