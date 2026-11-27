# G-17 共通テキスト欄の右クリックメニュー

2026-11-28（日本時間）。G-16の比較候補と同じ現行C++版arm64 Releaseを使用した。ベースは `a4788270edaf7f785452203846cf51dbb68d2f4c` で、C++製品のローカル差分は保管済みのMIDI出力停止修正に一致した。比較用実行ファイルのSHA-256は `4436f9005fb7a2c56788906bf0f0212226adeacfffe967f85b05cefed7ec4d74`。現行版のScript Sourceの右クリックからCut、Command＋Zでの復元を確認し、固定JUCEの `TextEditor` でメニューの順序と有効条件を照合した。[現行版の比較](rust-reconstruction-script-messages-2026-11-28.md#次の比較) · [固定JUCEのメニュー](../../third_party/JUCE/modules/juce_gui_basics/widgets/juce_TextEditor.cpp#L1521)

Rustではドック内のProperties、ダイアログ、浮動Propertiesから同じWindowsクラシックのテキストメニューを開く。選択範囲を保ったまま、Cut、Copy、Paste、Delete、Select All、Undo、Redoを呼べる。Copyと履歴には操作可否を設定した。クリックと矢印・Returnを扱い、Escまたは実行で閉じると編集欄へフォーカスが戻る。キーボードのクリップボードと履歴操作は同じ処理を通る。入力中はテキストと選択範囲の履歴を扱い、各編集欄の確定後は既存の文書別Undo／Redoを使う。IMEでは確定した操作を履歴に登録する。[共通入力とメニュー](../../apps/rust-prototype/src/gui/text_edit.rs) · [浮動Properties](../../apps/rust-prototype/src/gui/palette.rs)

## 増分候補の操作確認

Retina 2倍・1280 pt・GPUでS5 `Script Audition Proof.pro` のScript Designerを開いた。Script Sourceの右クリックで7項目を表示した。初回はUndo／Redoが無効、下矢印でCutにフォーカスし、Returnで空欄になった。切り取り直後はCopyとRedoが無効で、Undoで本文が復元した。Redoで再度空欄にし、Pasteで本文を取り戻した。Select All、Copy、DeleteとCommand＋Vでも同じ結果になった。Escは入力を保ってフォーカスを編集欄へ戻した。SegmentのStart Beatを未選択の状態から右クリックし、Esc後に値1の入力欄へフォーカスが戻った。[試行の候補と作業コピー](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-work-path.txt)

View → Properties Window → Float Propertiesで浮動窓へ切り替えた。Segment nameを右クリックし、CutとCommand＋Zで `Scene Arrangement` が復元した。同じ欄でmacOS日本語IMEを使った。変換中の強調表示を実機で確認し、Escによる取消しで元の名前に戻った。再度入力して `日本語` を確定した後、右クリックのUndoで `Scene Arrangement`、Shift＋Command＋Zで `日本語` を確認した。7件のRustテストには多バイトの選択復元、Redoの無効化、次の欄への切替による履歴初期化を含む。[操作とIMEイベント](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-work-path.txt)

## 保存比較用の入力

S5の `Scene Arrangement.sgp` を素材ごと複製した。現行版は2拍目の `日本 Beat Cue` をダブルクリックして歌詞のプロパティを開き、先頭2文字を `境界` に置換し、Save Fileを選んだ。保存したSGPはG-13と同じSHA-256 `760d252e1521297dc941fbb36030c001773b90ed6b9b38bbd3e504d47e4cf45f`。[両版の作業コピー](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-clean-path.txt)

## クリーン展開候補の照合

固定JUCE `d60b7a78030661574a615b586d9325ba7a7fa7dd`、固定GeneralUser GS、Cargo.lockを使い、ルートの `macos-release` から両版をクリーン構成・ビルドした。CTest 158件とRust 7件が成功し、RustのZIP展開後の署名を照合した。S2 Stage、S3 DLS・Wave、S4埋め込み／外部Style、S5 Scene、S6復旧の範囲WAV 6本は、固定した最新C++ Releaseとバイト一致した。[ソース差分、構成と試験ログ](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-clean-path.txt)

| 配布候補 | SHA-256 |
| --- | --- |
| Producer Rust Prototype.zip | `32c58d933f086c39d4b197be524abb2746eb44418442f967b08e49de8a700a25` |
| 展開したRust実行ファイル | `9746754951c846955228d2c900e0f6fce430a523763772220c9da5ba6ce18648` |
| 展開したネイティブブリッジ | `63fb9ce0f4efab22aeeec85310ad2a58fffd5ba5fba694cf0269dfa69ca23969` |

macOS 15.8.3 arm64の実機で、展開候補をRetina 2倍・1280 pt・CPU描画で起動した。S5の2拍目の歌詞からPropertiesを開き、`日本` を選択したまま右クリックした。クラシックの枠、区切り線、無効項目と選択範囲を画面で確認した。Pasteで `境界 Beat Cue`、Undoで `日本 Beat Cue`、Redoで `境界 Beat Cue` に戻り、確定後は左右2件の歌詞と開始・所属位置768 tickを保持した。保存したSGPは現行版とバイト一致した。GPUで別起動すると `境界 Beat Cue` を復元し、通常のPlayで3,072 tick・2.000秒で自然終了した。JUCE 48 kHz／512 framesで非ゼロ35,439 frames、DLS 36,000 frames、期限超過・欠落0、停止後のピーク0を確認した。[歌詞の保存値、再演奏とCore Audio](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-clean-path.txt)

同じ展開候補のGPU・900 ptでS1のAlphaとBravoを開いた。Bravoの末尾の `o` を選択し、日本語IMEの変換中の強調表示、Escによる取消し、`Brav日本語` の確定を確認した。右クリックのUndoで `Bravo`、Shift＋Command＋Zで `Brav日本語` に戻り、フォーカスを保持した。保存したBravoはG-11の同じ名前を保存したSGPとバイト一致し、Alphaは今回の入力とバイト一致した。別起動後、ツリー・編集欄・Timelineで `Brav日本語` を復元し、Alphaへ切り替えるとAlphaの名前とTimelineが表示された。[S1の入力、保存値とIMEイベント](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-clean-path.txt)

同じ展開候補のGPU・1280 ptでG-16のCRLF Scriptを開いた。Shift＋F10、下矢印、ReturnでCutを実行し、Command＋Zで元のソースを復元した。ApplyとSave Project後に保存SPPはG-16とバイト一致した。Routine `CrLfProbe` を呼び、Message Windowのアクセス可能な行で `CRLF 日本 preserved` を確認した。[Scriptの保存と実行](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-clean-path.txt)

候補と入力、保存物、ログをCT2000X8へ保管し、197ファイルを作業コピーとSHA-256で照合した。保管先の展開候補も署名検証を通過した。[保管先](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-archive-path.txt)

## 続きの比較

S5のLyricが編集中にAccessKitへ2つの編集欄として現れることを実機で確認した。次の比較のため、現行版の別コピーで `日本 Beat Cue` の先頭2文字をマウスで選択し、右クリックのCutで ` Beat Cue`、Command＋Zで `日本 Beat Cue` に戻ることを確認した。入力SGPは保持した。次はRustの選択ドラッグ、右クリック後のフォーカス、描画上の1欄に対応するAccessKitノードを照合する。IMEは欄内の変換表示と確定・取消しを確認済みで、OS側の独立候補ウィンドウの位置は引き継ぐ。[実機AXの観測](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g17-clean-path.txt) · [現行版のマウス選択・Cut・Undo](../../local/evidence/rust-reconstruction-script-paste-2026-11-27/g18-selection-baseline-path.txt)
