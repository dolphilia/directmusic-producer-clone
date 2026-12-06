# Helpの索引と本文検索をAppKitの単行入力に接続

2026-11-30。比較基準は展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作の展開arm64実行ファイルは `c11705e6625f67a6141ff46f8c51558096ffc82c5d606401d54e69a9e3e2e184`、アドホック署名ZIPは `3c81ce49442e4322308a9a9649a7368cef560202792c0a738b275fd6dce8c170`。空の場所へ展開して `codesign --verify --deep --strict` を実行した。`Count Study.pro`（`e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440`）の別コピーを1280 pt・Retina 2×で開き、F1からHelpへ入った。両候補ともAppKit窓・共通部品とエディターのReskia設定を有効にし、試作には `PRODUCER_NATIVE_HELP_QUERY=1` を追加した。設定SHA-256は日本語が `edd4f274bf5f43665587d8d164d78291843e16c8cf8b574d8201d24534d8f8e6`、英語が `d240fd6f67bac50b6fbe1e22a3ad02ec3a19fd1af7dc7987b2237d95673a22de`。[Help入力の先行比較](macos-reskia-tree-help-input-icons-2026-11-29.md)

索引と本文検索の単行入力をAppKitフィールドエディターに移し、確定した入力を既存カタログへ渡す。候補・未確定範囲・選択とキャレットはAppKitの入力経路。記事と検索結果の描画は移行用ホスト側にある。先行候補の入力欄AXは `AXTextArea`、試作は `AXTextField`。索引と検索のAX矩形は先行 `(325, 272, 226, 25)`、試作 `(324, 271, 228, 27)` ptで、先頭の結果行の矩形は一致した。[Helpの入力接続](../../apps/desktop/src/appearance/HelpWindow.cpp)

- **日本語**。索引に「セグメント」の候補を出し、Escで空欄へ戻した。再入力して確定し、索引の上位3行を照合した。選択してコピーし、本文検索に貼り付けた。「発音」の変換を取り消して再入力し、Returnで記事を開いた。閉じると元のSix Eightへ戻り、Projectと参照ファイルを維持した。索引の変換中文字の矩形は `(330, 277, 70, 14)` から `(327, 272, 69, 17)`、検索は `(330, 277, 28, 14)` から `(327, 272, 28, 17)`。候補一覧は幅274 pt／244 pt、高さ280 ptを保持し、左上は `(314, 296)` から `(311, 295)`。索引の変換中、検索の変換中、索引確定後の入力欄の24,624画素でRGB差はそれぞれ17,387、16,057、5,546画素。入力欄の外周と、AppKitの変換中文字・下線の出方も比較範囲に含む。
- **英語**。索引へ `Segment`、本文検索へ `Boundary` を入力した。索引でTabを押してAXフォーカスが `Help index` の一覧へ移り、検索で該当しない語を入力すると未一致の表示が出た。検索語を戻してReturnで記事を開き、Command＋Wで元の文書に戻る。入力ファイルは両候補で全バイト一致した。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-script-source-and-help-tab/` と `help-query-tests/`。`matched-reference-direct/`、`matched-tab-direct/`、`reference-en-direct/`、`tab-en-direct/` の `help/` に画像、窓一覧、AX、入力ハッシュと通常ログを保存した。試験後は入力ソースとクリップボードを復元した。単行入力を共用した候補 `df978b2c…` でTree改名の日本語入力、Esc、貼り付け、保存と別起動を再試験した。証拠は `tree-rename-tests/help-regression-direct/`。Releaseの全160 CTestと旧構成の全159 CTestが成功した。

入力欄の枠をReskiaで揃えた候補 `a13ebcbc…` で、同じ日英の操作、候補の取消し、記事への移動とTabを再試験した。先行候補との色成分差が4を超える画素は、日本語の索引変換中が9,605→7,388、検索変換中が5,578→3,431、索引確定後が5,518→1,566。証拠は `matched-framed-final-direct/`、`framed-final-en-direct/`、`pixels-framed.txt`。[再試験に使った展開実行ファイルとZIP](macos-juce-retirement-script-input-2026-11-30.md)
