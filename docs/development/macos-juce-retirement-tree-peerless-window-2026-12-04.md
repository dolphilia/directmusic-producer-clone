# 浮動Project TreeのAppKit窓とキーボード

2026-12-04。段階6b。標準の浮動Project Treeから埋め込みJUCE peerを外した。AppKitの窓にタイトル、閉じるボタン、Treeの表示範囲を直接置き、Reskiaで描く。ドック中と浮動中の行は同じAppKit Outlineが扱う。矢印、Home／End、Page Up／Down、Return、F2、Shift＋F10、削除、F1を既存のTreeの操作へ渡す。浮動の改名・メニュー・ドラッグ開始点もAppKitの座標を使う。主窓のドック取っ手と分割線、Timeline側のドロップ判定は後続の範囲に含める。[入力とTree](../../apps/desktop/src/appearance/AppKitProjectTreeRows_mac.mm) · [浮動窓](../../apps/desktop/src/appearance/NativeFloatingPalette_mac.mm) · [配置と操作](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `e4cd8b1028d0a988dd065d8fe22c4eac21b98914395635e8c6da1cbea4c5ad0e` |
| 署名済みZIP | `6d02dd3d5c4b0c2943e188f46637a58d38efdb0c11d191aba6a99ee8a016b977` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準ReleaseのCTest全160件と比較構成の全159件が通過した。展開したアプリのアドホック署名と再リンクした `__TEXT,__text` を照合した。描画専用81オブジェクトのJUCEヘッダー参照は0件。標準のリンク入力には `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-tree-peerless-first-mouse-signed.zEsfo7/)

`Windows Focus Baseline.pro` の英語2×と日本語1×で、行の選択・展開、改名と取消し、親子メニュー、Esc、フォルダーの移動・複製を照合した。AXでは行番号、選択、親子、展開、AXPress、メニューとフォーカスを照合した。Home／End、Page Up／DownとShift＋下矢印で選択行が変わることを確認した。深いTreeの行の縦横の往復座標は先行候補と全て一致した。日英の行ドラッグと日本語の初回描画失敗からの復旧も確認した。[操作とAX](../../local/juce-retirement-dec01/appkit-tree-peerless-accepted-proof/) · [深いTreeの座標](../../local/juce-retirement-dec01/appkit-tree-peerless-accepted-proof/tree-scroll-en2/scroll-positions.txt)

浮動Treeを開いた時点で埋め込みpeerの診断値は `false` だった。英語2×で浮動窓のタイトルを最初に掴み、Escで `(665, 557)` ptの184×304 ptへ戻した。閉じるボタン、主窓からの再表示と位置の復元、右側への再ドックを確認した。日本語1×の浮動メニューと、英語の浮動行からF1でHelpを開く操作も通過した。初回の自動試験では別アプリのmacOSダイアログが閉じるボタンとWaveの行に重なったため、同じ実行ファイルで試験座標を移した。アーカイブの画像は対象のドラッグ窓だけを指定して採取した。[浮動と再ドック](../../local/juce-retirement-dec01/appkit-tree-peerless-accepted-proof/peerless-dock-retest-en2/) · [日本語メニュー](../../local/juce-retirement-dec01/appkit-tree-peerless-accepted-proof/tree-floating-ja1/) · [F1の照合](../../local/juce-retirement-dec01/appkit-tree-peerless-accepted-proof/help-f1/)

`Layer Study.pro` の浮動Treeから `Chime.wvp` をTimelineへ運び、Esc、許可レーンへの解放、Undo／Redo、保存・別起動を照合した。保存した `Layer Host.sgp` のSHA-256は `65fe79ddcf30122c9d4a58749e78aaeff72f89180f4d71589114d5b465b7b6bd`。0〜6,144 tickの48 kHz範囲WAVは `5bb63fce02df4fe5c1734c0a2217658bbbc9e885e1c5efe9e417b52017aadd16`。どちらも先行候補と全バイト一致した。48 kHzのCore Audioでは2回の再生でWaveを計45,056フレーム処理し、停止後のピークは両方0だった。音響録音と聴取は統合受入へ引き継ぐ。CT2000X8に候補と証拠を保管し、265件の候補ファイル、485件の証拠ファイルとアプリ署名を照合した。[Waveと音声](../../local/juce-retirement-dec01/appkit-tree-peerless-accepted-proof/floating-wave/wave-reskia-standard/) · [外部保管台帳](../../local/external-storage/juce-retirement-tree-peerless-window-2026-12-04.tsv)
