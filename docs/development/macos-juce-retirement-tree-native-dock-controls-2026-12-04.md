# Project Treeのドック取っ手と幅調整のAppKit入力

2026-12-04。段階6b。標準のProject Treeでは、ドック取っ手と分割線のポインター、カーソル、フォーカス、幅のAX値をAppKitが扱う。取っ手と分割線は主窓のネイティブ面に置き、Reskiaで描く。案内線の表示、幅とドック位置の設定、浮動窓への引継ぎは従来の操作へ渡す。[AppKit入力](../../apps/desktop/src/appearance/AppKitProjectTreeDockControl_mac.mm) · [ドックの操作と配置](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `a51a60de39ca38c98a1803214c2883c5330e7aaf44f1bc30ca529dcdf3dfb37d` |
| 署名済みZIP | `2e41324f514d08673e8cbf33829ea50816809b0afc25922650a55c6b26173676` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Windows Focus Baseline.pro` の英語2×では左ドックで右・左キーの幅184→192→184 ptと、29 ptドラッグの184→213 ptを確認した。日本語1×の右ドックでは右・左キーの幅184→176→184 pt、同じ方向の29 ptドラッグで184→155 ptだった。左右とも保持中のガイドは4 ptで、Esc後に従来の幅と作業領域へ戻った。AXSliderにフォーカスを移して矢印操作し、Tree行に戻るとフォーカス表示が消えた。AXの幅範囲は最小32 pt、最大は窓幅に応じて英語1246 pt、日本語866 ptで、AXValueから両方を215 ptに変更できた。先行候補ではマウスとキーの照合が通り、外部AXによる値の指定はエラーを返した。[英語の幅調整](../../local/juce-retirement-dec01/appkit-tree-native-dock-accepted-proof/native-divider-en2/) · [日本語の右ドック](../../local/juce-retirement-dec01/appkit-tree-native-dock-accepted-proof/native-divider-right-ja1/) · [先行候補のログ](../../local/juce-retirement-dec01/appkit-tree-native-dock-accepted-proof/reference-divider-en2.driver.log)

初回サーフェス作成失敗の英語1×でも幅の入力、診断PNGと表示の復旧を確認した。ドック取っ手を使った保持とEsc、浮動化、閉鎖・再表示、タイトルのEsc、右側への再ドックが通った。浮動Treeからの `Chime.wvp` の配置、Undo／Redo・保存・別起動を再試験し、SGPと48 kHzの範囲WAVは先行候補と全バイト一致した。同じ保存状態をCore Audioで2回再演奏し、Waveの計44,544フレームと2回の停止後のピーク0を確認した。[初回失敗と診断](../../local/juce-retirement-dec01/appkit-tree-native-dock-accepted-proof/native-divider-fault-en1/) · [浮動と右ドック](../../local/juce-retirement-dec01/appkit-tree-native-dock-accepted-proof/native-dock-en2/) · [Wave配置と音声](../../local/juce-retirement-dec01/appkit-tree-native-dock-accepted-proof/floating-wave/wave-reskia-standard/)

標準ReleaseのCTest全160件と比較構成の全159件が通過した。展開候補の署名と再リンクした `__TEXT,__text` を照合した。描画専用82オブジェクトのJUCEヘッダー参照は0件。標準のリンク入力には `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。CT2000X8へ保管した候補265件、証拠277件のハッシュと展開候補の署名を照合した。主窓の埋め込みpeerと共用ツールバーの残件へ進む。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-tree-native-dock-controls-signed.d7CuX7/) · [外部保管台帳](../../local/external-storage/juce-retirement-tree-native-dock-controls-2026-12-04.tsv)
