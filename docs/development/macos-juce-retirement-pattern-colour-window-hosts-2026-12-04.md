# Pattern Partと音符配色の外枠からDialogWindowを撤去

標準macOS Releaseでは、Add New Part Displayと2つのPart候補窓、音符のColor窓の外枠を `Component` に変えた。AppKitが窓の位置、タイトルと閉鎖を扱い、Colorの展開では同じAppKit窓の幅を広げる。本文の部品、モーダルと編集コマンドには埋め込みpeerを使う。比較構成では `DialogWindow` を使う。[Pattern Part](../../apps/desktop/src/editors/Timeline.cpp:162) · [音符配色](../../apps/desktop/src/editors/NoteColourDialog.cpp:413)

署名済み展開候補の実行ファイルSHA-256は `a2941e0d5307b0f1785da3c1cbf84e52ad7b51f3290c2ff3f43f7d931fac4ee5`、ZIPは `3467c7e30c1064aa24598635ec1ce07eeea2bff2619abb9d3e09340ca108345d`。標準ReleaseのCTest 160件と比較構成159件が成功した。再リンクした実行コードは展開候補と一致した。`Timeline.cpp.o` と `NoteColourDialog.cpp.o` の `DialogWindow` コンストラクター参照は比較構成だけにあり、標準でJUCE `DesktopWindow` を直接参照するソース単位は4から2になった。製品リンクには `juce_graphics` 18、`juce_gui_basics` 5オブジェクトがある。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-pattern-colour-component-signed.3T6Dos/)

`S4 Integration.pro` の `Embedded.sgp` で日英のLink To Existing Part、Select PartRef to display、フォーカス、Esc、確定と別起動を照合した。英語2×の3窓は先行 `f696d73a…` と位置・寸法が一致し、親は `(621,367)` の312×163 ptだった。初期画面は親3,317／203,424画素、Link 3,552／223,040、Display 3,465／195,488画素に差があり、最大チャンネル差は6だった。日英のリンクと表示の保存SGPは先行と全バイト一致した。英語のPChannel 10をReturnで作成し、Create New Partへ戻るフォーカス、Undo／Redoと別起動を確認した。同じ画面での2×→1×→2×による描画失敗から復旧し、診断PNGを採取した。[日英の操作と画素](../../local/juce-retirement-dec01/appkit-pattern-colour-component-proof.FWcEuGDw/) · [新規作成](../../local/juce-retirement-dec01/appkit-pattern-colour-component-proof.FWcEuGDw/signed-pattern-create-verified-en2/)

Pattern Part編集後の0〜6,144 tickの48 kHz WAVは先行と全バイト一致し、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。Core Audioの非ゼロ出力1,590,287フレームとDLS発音384,000フレームも先行と一致した。自然終了後のピーク、外部callback欠落、期限超過、配送欠落は0件だった。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-pattern-colour-component-proof.FWcEuGDw/pattern-part-display-audio/report.json)

`Part Study.pro` の `ColorStudy.sgp` で英語2×のコンパクト幅260 ptと展開幅513 pt、高さ372 pt、初期位置 `(937,202)` が先行と一致した。1×のRGB入力とTab、取消し、カスタムへの追加、Undo／Redo、別起動を確認した。日本語の初回失敗から復旧した試行を含め、`247B5A` の保存SGPは先行と全バイト一致した。SHA-256は `2747f26e279e504e90d49ccd8ddc6874eced9f2920cf97f4c88f275b6a90a016`。英語2×の診断PNGは1,026×688 pxだった。[配色の操作と保存](../../local/juce-retirement-dec01/appkit-pattern-colour-component-proof.FWcEuGDw/colour/) · [画素比較](../../local/juce-retirement-dec01/appkit-pattern-colour-component-proof.FWcEuGDw/colour-pixels.txt)

候補264ファイルと検証資料723ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-pattern-colour-window-hosts-2026-12-04.tsv)
