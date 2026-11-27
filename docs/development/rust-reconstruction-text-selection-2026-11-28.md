# G-18 テキスト欄のマウス選択とアクセシビリティ

2026-11-28（日本時間）。比較はG-14から使用している現行C++版macOS arm64 Releaseで行った。ソースは `a4788270edaf7f785452203846cf51dbb68d2f4c` と記録済みの共用MIDI出力停止差分を使用し、C++製品の作業差分が保管パッチに一致することを確認した。実行ファイルのSHA-256は `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74`。[固定したC++候補](rust-reconstruction-midi-teardown-2026-11-28.md) · [前回の入力欄メニュー](rust-reconstruction-text-menu-2026-11-28.md)

S5の `Script Audition Proof.pro` を素材の相対配置ごと両版に複製した。入力SGPのSHA-256は `40c93c2f3d4a63c49e749c543ae4d4e4b222f46c2765e7187c8e51c0e7bbc19b`。現行版では2拍目のLyricをダブルクリックしてPropertiesを開き、先頭の `日本` をマウスで選択した。右クリックのCutで ` Beat Cue`、Undoで `日本 Beat Cue` に戻った。別コピーで同じ範囲をドラッグして `境界` に置換し、Save File後のSGPがG-17の比較値 `760d252e1521297dc941fbb36030c001773b90ed6b9b38bbd3e504d47e4cf45f` に一致した。[現行版のマウス操作と保管入力](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-selection-baseline-path.txt) · [保存結果](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-clean-path.txt)

Rustの共通入力欄で、描画に使用する組版からポインター位置を文字境界に換算する。初回クリックの全選択を保ち、初回からドラッグを始めると押下位置に選択の起点を置く。編集中のクリック、Shift＋クリック、ダブルクリックの単語選択、両方向のドラッグを同じ編集状態に接続した。右クリックでは作った選択を保ち、マウスを離すと選択ドラッグを終了する。ドック内、ダイアログ、浮動Propertiesで処理を共用する。既存のテキスト入力コントロールが描画位置を持つ場合は、そのAccessKitノードへ値とフォーカスを公開する。[共通の選択とフォーカス](../../apps/rust-prototype/src/gui/text_edit.rs) · [浮動Properties](../../apps/rust-prototype/src/gui/palette.rs)

増分候補をRetina 2倍・1280 ptで起動し、S5の歌詞欄の逆方向ドラッグから右クリックして `日本` だけを切り取った。表示上の入力欄は1つで、AXでもLyricは1ノード、Cut後に同じノードがフォーカスされた。Undo後に `Beat` をダブルクリックしてCutすると `日本  Cue` になった。UndoとCancelで一時編集を取り消した。[入力、AXとテストログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-work-path.txt)

## クリーン展開候補の照合

固定JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd`、固定GeneralUser GS、Cargo.lockでルート `macos-release` から両版をクリーン構成・ビルドした。CTest 158件、Rust 7件が成功し、ZIPから展開したRust版の署名を照合した。S2 Stage、S3 DLS・Wave、S4埋め込み／外部Style、S5 Scene、S6復旧の範囲WAV 6本は固定した最新C++ Releaseとバイト一致した。[構成、ソース差分、テストとWAV](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-clean-path.txt)

| 配布候補 | SHA-256 |
| --- | --- |
| Producer Rust Prototype.zip | `6bdbf2ab296445131362f112b6a7f431513aec2a92582c07741d1aca1cb5d857` |
| 展開したRust実行ファイル | `b72102074c6073b3e96e86d729e6157c71d5f61afda8a7e536d198d4fa929611` |
| 展開したネイティブブリッジ | `18689db883fdcdffff05ed27fbe8baad84535e8cc6aecb8931ca0fe11a16f547` |

macOS 15.8.3 arm64の実機で、展開候補を1280 pt・Retina 2倍・CPU描画で起動した。S5では歌詞欄に初めて触れる操作として左から右にドラッグし、右クリックのDeleteで `日本` だけを削除した。単一のLyricノードが編集値を持ち、実行後も同じノードへフォーカスが戻った。Undoで選択を復元し、右クリックのPasteで `境界 Beat Cue` に置換した。Project保存後のSGPは現行版とバイト一致した。GPUで別起動すると変更した歌詞を復元し、通常のPlayで3,072 tick・2.000秒で自然終了した。JUCE 48 kHz／512 framesで非ゼロ35,439 frames、DLS 36,000 frames、期限超過・欠落0、停止後のピーク0を確認した。[実機AX、保存物とCore Audio](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-clean-path.txt)

同じ展開候補のGPU・900 ptでS1のAlphaとBravoを開いた。浮動Propertiesの名前欄でBravoの末尾 `o` をドラッグして選択し、右クリックをEscで閉じたあとも選択を保った。日本語IMEの欄内の変換表示、Escによる取消し、同じ範囲への `Brav日本語` の確定、UndoとRedoを確認した。保存したBravoのSHA-256は `2ed33c5084d6be10c89d0321efa93619103931e03ad530e6520d03388af743ce` でG-11の保存値とバイト一致し、Alphaは今回の入力と一致した。別起動でツリーとTimelineに `Brav日本語` が復元された。OSの独立した候補ウィンドウの位置は継続項目とした。[浮動窓、IMEイベントと保存値](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-clean-path.txt)

候補、Project、保存物、設定、試験ログ、次のScript比較入力をCT2000X8へ複製した。205ファイルのSHA-256が作業ディスクと一致し、保管側のRust展開アプリも署名検証を通過した。[保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-archive-path.txt)

## 次の比較

最新C++版のScript Designerでは、Source欄に複数行が表示され、ホイールでスクロール値が0から43に変わると下部の `LogLate` 全体が見えた。上へ戻すと値は0へ復帰した。G-16のCRLF入力の別コピーで下端に移動し、`CrLfProbe` の `preserved` をダブルクリックして `確認済み` に置換した。保存SPPのSHA-256は `809897a35933f924c2bb338e105658ff440448068e36794ce686f16ec1963afa`。独立した検査で変更はその1箇所に限られ、CRLF 45組を保持した。Routineの実行では `CRLF 日本 確認済み` がMessage Windowに現れた。[次の比較用の現行版保存物](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g19-script-baseline-path.txt)

RustのG-18展開候補では同じCRLF入力を開き、Script Sourceに先頭行だけが描画され、ホイールで後続行が表示されないことを実機で確認した。次はScript Sourceの複数行表示を入力位置、選択、縦スクロール、IMEの位置と揃え、スクロール先の行の編集、保存、別起動、Routineの実行を比較する。[両版のScript表示の観測](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-clean-path.txt)
