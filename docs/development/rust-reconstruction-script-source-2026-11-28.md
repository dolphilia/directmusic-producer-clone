# G-15 Script Sourceの貼り付け・保存・別起動

2026-11-28（日本時間）。G-14で検証した現行C++ ReleaseとRustの展開候補を使い、`Script Audition Proof.pro` を素材ごと別々に複製した。元の `Scene Controller.spp` はLFのインラインScriptを持つ。既存のソースに `Sub ClipboardProbe()` と日本語を含むTraceを追加し、CRLFで貼り付けた。[比較候補とハッシュ](rust-reconstruction-midi-teardown-2026-11-28.md) · [独立した作業コピーと貼り付け入力](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g15-work-path.txt)

現行版ではTreeのScriptからDesignerのSource欄を開き、内容を貼り付けてSave Fileを選んだ。Rustの1280 pt・Retina 2倍・GPUではEdit Sourceから貼り付け、Applyで確定してFile → Save Projectを選んだ。両版とも `ClipboardProbe` が一覧に現れ、Call Routineから `Clipboard 日本 confirmed` をMessage Windowで確認した。保存したSPPはバイト一致し、SHA-256は `3189ce93c2fb7f119d317181ab6c974e860a21e8e7c35ae3a6e17e551f6059dd`。独立したRIFF読み取りで `scsr` のLF、既存ソースと追加Routineを含む915文字が期待値に一致した。[保存SPPとソース](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g15-work-path.txt)

別々に再起動した。現行版は保存したProjectを開き、Rust版は保存設定から同じProjectを復元した。両版でTreeからScriptを開き、復元された `ClipboardProbe` を選んで再実行し、同じ日本語通知を確認した。RustではMessage Windowに通知が表示され、確認したAccessKitのツリーには通知行の本文が現れなかった。現行版は本文を行として公開した。共通テキスト欄の右クリックメニューと、通知行のアクセシビリティを次に照合する。入力ScriptがCRLFを保存しているケースも、既存の改行を扱う回帰として残す。[作業コピーと候補](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g15-work-path.txt)

両版の作業Project、貼り付け入力、保存物、設定をCT2000X8へ複製し、24ファイルのSHA-256を照合した。両アプリはG-14の保管物を参照する。[G-15の保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g15-archive-path.txt) · [G-14のアプリ保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g14-archive-path.txt)
