# Project Treeの行ドラッグ追跡をAppKitへ移行

2026-12-04。JUCE描画退役の段階6b。Project Treeの行ドラッグは既存のAppKitプレビューから、移動と左ボタン解放を受け取る。Esc、アプリの非アクティブ化、親窓の閉鎖を同じ窓で監視する。行ドラッグ専用のJUCEマウスリスナーと、ドラッグ中のマウス入力ソースの検索・保持を外した。ドロップ先は既存のProject Tree・文書・作業領域の判定に渡す。この候補のドラッグ開始、行選択、アクセシビリティは既存の行コンポーネントを使う。[AppKitのイベント配送](../../apps/desktop/src/appearance/NativeDragPreview_mac.mm) · [ドロップ先への接続](../../apps/desktop/src/appearance/ReskiaDragImage.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `cc1d8353f9567d5bbdabd2cda45dcd88828c69734a7f714c1b7f2bc5217a2ad6` |
| アドホック署名済みZIP | `18793b34b19d74930140d0e2528075b06ffe682af72d8de9fc9379d465855d84` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

標準ReleaseのCTestは160件、比較構成は159件が通過した。描画専用80オブジェクト中のJUCEヘッダー参照は0件で、標準の製品オブジェクトからのJUCE Graphicsメソッド・Viewport・ScrollBarの直接参照は0翻訳単位。`juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトがリンク入力に残る。[署名済み候補とリンク監査](../../local/juce-retirement-dec01/appkit-tree-appkit-pointer-signed.YHIWKt/)

`Windows Focus Baseline.pro` で英語2×の保持位置 (670, 308, 134, 16) ptが先行候補と一致した。Escと対象外での解放の後に行を保持し、プレビューが閉じた。日本語1×の初回サーフェス障害でも選択とドラッグの取消しができた。英語でフォルダーを掴み、Escでの取消し、移動、Optionを押した複製を確認した。[保持、取消し、フォルダーと復旧](../../local/juce-retirement-dec01/appkit-tree-appkit-pointer-proof.v5LiAB/)

浮動したProject Treeから `Layer Study.pro` のChimeをWaveレーンへドラッグし、取消しと確定、Undo／Redo、保存と別起動を照合した。保存した `Layer Host.sgp` は先行と全バイト一致した。別プロセスで0〜6,144 tickを書き出した48 kHzのWAVも先行と全バイト一致した。WAVのSHA-256は `5bb63fce02df4fe5c1734c0a2217658bbbc9e885e1c5efe9e417b52017aadd16`。同じ候補のCore Audioコールバックで48 kHzのWave発音を2回確認し、停止後のピークは両方0だった。[Wave配置と別起動](../../local/juce-retirement-dec01/appkit-tree-appkit-pointer-proof.v5LiAB/floating-wave/wave-reskia-standard/) · [先行のWave配置と範囲WAV](macos-juce-retirement-project-tree-appkit-row-window-2026-12-04.md)

署名済み候補と操作・音声資料をCT2000X8へ保管し、ファイルのハッシュと展開したアプリの署名を確認した。[外部保管台帳](../../local/external-storage/juce-retirement-tree-appkit-pointer-2026-12-04.tsv)
