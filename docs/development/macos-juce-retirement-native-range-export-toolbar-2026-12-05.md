# 音声の範囲書き出しの進捗と取消しを主窓へ直接配置

2026-12-05。段階4・6b。Export Audioの進捗、Cancel Export、行の枠をAppKitの主窓に直接置いた。進捗の数値をAppKitの読み取り専用アクセシビリティ要素に出し、Reskiaで比率と未確定の帯を描く。macOS標準構成から旧進捗コンポーネントとそのタイマー、ボタンと行枠の配置コンポーネントを外した。進捗更新は既存の書き出し処理のポーリングを使う。[AppKitの実装](../../apps/desktop/src/appearance/NativeExportToolbar_mac.mm) · [書き出し状態の更新](../../apps/desktop/src/Main.cpp)

署名ZIPは `fdb79c021bcec53b3030cdd05d4ed5ee6f3b398199b40a8eb2640602c83f584a`。新規展開したarm64実行ファイルは `ce662ca5f7d795cd4e8ca424be480d170450da0aac79291ed0ae54714400f880`。標準160件と比較159件のCTestが通過した。再リンクの実行コードは展開候補と一致し、描画専用140オブジェクトのJUCEヘッダー参照は0件。製品の静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補と監査](../../local/juce-retirement-dec01/appkit-native-range-export-toolbar-signed.NP5gWn/)

英語2×と1×の `BandProject.pro` で長時間の範囲を書き出し、進捗が224×24 ptの欄で増加することを確認した。2×では0.0109→0.0212、1×では0.0096→0.0208を採取した。1×は初回の進捗面作成失敗から復旧した。両方でCancel Exportから行が消え、出力先に一時ファイルが残らないことを確認した。英語2×のCancel Exportは位置・寸法が先行と一致し、表示領域の10,176画素もすべて一致した。[英語2×](../../local/juce-retirement-dec01/appkit-native-range-export-toolbar-proof.nunwpp/candidate-export-en2/) · [英語1×と復旧](../../local/juce-retirement-dec01/appkit-native-range-export-toolbar-proof.nunwpp/candidate-export-fault-en1/) · [取消しボタンの画素比較](../../local/juce-retirement-dec01/appkit-native-range-export-toolbar-proof.nunwpp/pixels/cancel-comparison.txt)

取消し後に同じProjectで0〜3,072 tickを再度書き出した。両倍率とも48 kHz、16-bitステレオ、96,000フレームで、先行のWAVと全バイト一致した。WAVのSHA-256は `aa7a37c23a725fdf051d5dbe097c722569b846b08c9ee4b40e687206ae985deb`。試験Projectは操作前後で一致した。候補と試験結果をCT2000X8へ保管した。[先行の確認](macos-juce-retirement-export-progress-control-2026-12-04.md) · [保管台帳](../../local/external-storage/juce-retirement-native-range-export-toolbar-2026-12-05.tsv)
