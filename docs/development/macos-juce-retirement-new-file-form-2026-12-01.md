# Create New File(s)の名前欄とフォーム

2026-12-01（日本時間）。段階2。Create New File(s)で、既存の種類一覧を囲む背景・ラベル、Use Default Names、OK／CancelをReskia専用面へ移した。名前欄にAppKitの単行入力を接続し、AppKitがモーダルの窓を所有する。種類一覧の選択、チェックとボタンの操作・AXは既存コンポーネントが仲介する。名前欄と一覧、チェック欄のTab移動を維持した。Reskiaなしの比較構成は従来のフォームを使う。[フォームと窓](../../apps/desktop/src/editors/NewFileDialog.cpp) · [AppKitの名前欄](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm) · [種類一覧の先行受入](macos-juce-retirement-new-file-choice-rows-2026-12-01.md)

## 候補と素材

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `4e1fca66110628b182438638899ec4e013f5e5c62ec34ffd8004243f3d099af3` |
| アドホック署名済みZIP | `cc44553145b44173122866dfdd4387abe32b5e408a4b418f8981a593beb1202b` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| 入力 `Start Length Proof.pro` | `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204` |

直前の統合候補はNew Projectを移した `aef4f45d…`。画面と保存値の比較基準には種類一覧を移した `2ea01f19…` の記録を使った。新候補はZIPから空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。標準ReleaseのCTest全160件と比較構成の全159件が通過した。共用描画、AppKit入力のコンパイル依存にJUCEヘッダーはなかった。[候補と依存](../../local/juce-retirement-dec01/new-file-form-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/new-file-form-release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/new-file-form-compat-ctest.log)

## 操作と表示

英語1280 ptと日本語900 ptの各1×／2×で、Command＋Nから11種類を表示した。既定名を使う状態では名前欄が無効で、解除直後の空欄ではReturnで確定しなかった。名前を入力するとOKが有効になり、TabとShift＋Tabで名前欄とチェック欄を往復した。Escで取消した後の全入力ファイルが元と全バイト一致した。Project種別を指定し、入力した名前が次のNew Projectに渡ることと、取り消して元のProjectへ戻ることを確認した。[英語2×](../../local/juce-retirement-dec01/new-file-form-final-en2/) · [日本語2×](../../local/juce-retirement-dec01/new-file-form-final-ja2/) · [英語1×](../../local/juce-retirement-dec01/new-file-form-final-en1/) · [日本語1×](../../local/juce-retirement-dec01/new-file-form-final-ja1/)

任意名のScriptをReturnで作成し、BandとChordmapを既定名で複数作成して保存した。別プロセスで3文書がTreeへ戻り、保存の前後で既存Segmentを保持した。独立したRIFF読取りで、日英の4条件と強制失敗後の保存ファイルを先行と比較した。生成GUIDと参照のFILETIMEを揃えた結果は全バイト一致した。TreeのフォルダからのNewではProjectを除く10種類を表示し、取消し後も空のフォルダとProject一式を保持した。浮動Propertiesを開いた場合のメイン窓のキー状態は引き続き外枠の統合試験で照合する。[英語の保存・別起動](../../local/juce-retirement-dec01/new-file-form-final-en2/reopened.ax) · [独立したRIFF比較](../../local/juce-retirement-dec01/new-file-form-final-candidate/save-verification.json) · [フォルダの入口](../../local/juce-retirement-dec01/new-file-form-folder-en2/)

日本語2×の名前欄では、IME変換中の「あ」の表示とOKの無効を確認した。Returnで変換を確定するとフォームを開いた状態でOKが有効になった。貼り付けと作成・保存・別起動を再試験し、元の入力ソースへ戻した。[日本語IMEと保存](../../local/juce-retirement-dec01/new-file-form-ime-ja2/)

英語2×で種類一覧の初期、空欄、入力済み、複数確定の4状態を各139,784画素照合し、すべて先行と一致した。名前欄はAppKitのAXが境界を各辺1 pt広く報告する。先行の無効時と比べ、名前欄の枠の上辺と左辺が濃く見える。`--snapshot-new-file-choices` はフォーム全体を採取し、OS枠の境界を除いた256,360画素のRGB差は最大1だった。[初期の一覧比較](../../local/juce-retirement-dec01/new-file-form-final-en2/initial-list-comparison.json) · [診断比較](../../local/juce-retirement-dec01/new-file-form-final-en2/diagnostic-comparison.json)

`PRODUCER_NEW_FILE_FORM_SURFACE_FAILURE=initial` でAppKitの状態表示を経て復旧し、`resize` で同じ画面の2×→1×→2×の前フレーム保持を確認した。復旧後は境界を除く256,360画素が切替前と一致した。両条件で任意名・複数作成・保存・別起動を確認した。元の倍率へ戻した。倍率の異なる物理ディスプレイ間の移動は統合試験に引き継ぐ。[初回失敗](../../local/juce-retirement-dec01/new-file-form-initial-en2/) · [倍率変更の復旧](../../local/juce-retirement-dec01/new-file-form-resize-en2/recovery-comparison.json)
