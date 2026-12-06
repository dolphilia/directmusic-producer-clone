# StyleのPatterns・MotifsとVariation Compatibilityの表

Style DesignerのPatternsとMotifs、Pattern DesignerのVariation Compatibilityを共用の列、選択とセルAXへ移した。Chord Rhythm、Variationのマーク、見出しと色は各表のReskia描画を使う。クリック、Returnと右クリックから既存の文書操作へ渡す。[StyleとPatternの表](../../apps/desktop/src/editors/StyleEditor.cpp) · [共用表](../../apps/desktop/src/appearance/NativeFixedTable.cpp)

arm64署名済み実行ファイルのSHA-256は `388e5d5706ca5872546b835fe37c6e301cab3cdc63e9cb62c54a8d9b5b68b1f3`、ZIPは `907f3f425313cfecee549d593955fd55b432489b369ee2bb02b1dc81e4b57151`。標準160件、比較159件のCTestが通過した。標準の `TableListBox` 直接生成は2から1翻訳単位へ減った。描画専用61オブジェクトのJUCEヘッダー参照は0件。リンクには `juce_graphics` 18件、`juce_gui_basics` 5件が残る。[候補と監査](../../local/juce-retirement-dec01/appkit-style-column-tables-signed.J7M9r4/)

`Style Designer Study.pro` の `Heartland Study.stp` でPattern `A` とMotif `accordion` の選択、ダブルクリックによる文書の表示、Tempoと名前の確定・取消し、Undo／Redoと保存を先行 `0331991b…` と照合した。3状態でPattern行と見出し各99,000画素、Motif行各42,000画素が一致した。設定の保存STPは `a901f5010f1f3703051617bed55bb00c9b6e258be9854faa71d4deda0481743b`。別起動後に設定画面を開いている試行では、両候補でダブルクリックからの表示を観測できず、行を選んでReturnで `accordion` を開いた。候補の48 kHz試聴で測定時点の非ゼロ出力は19,454フレーム、外部callback欠落、期限超過、配送欠落は0件だった。[Styleの試験と画素](../../local/juce-retirement-dec01/appkit-style-column-tables-proof.Bt0fYL/) · [別起動の試聴](../../local/juce-retirement-dec01/appkit-style-column-tables-proof.Bt0fYL/candidate-reopened-retry/motif-core-audio.json)

Variation Compatibilityでは `A` の先頭行のMajor Iをクリックし、Compatibility Flagsが `0x7ffffffe` になること、縦横スクロール、Undo／Redoを確認した。見出しと行の各124,800画素は操作前後で先行と一致した。保存STPは両候補とも `d260173c323ebe6d34bb17243169dec2caf9fcf07e2122d32819bb0449df00f4`。日本語1×ではStyleとVariation表の初回描画障害から復旧した。[画素](../../local/juce-retirement-dec01/appkit-style-column-tables-proof.Bt0fYL/table-pixel-comparison.txt) · [日本語のVariation](../../local/juce-retirement-dec01/appkit-style-column-tables-proof.Bt0fYL/candidate-variation-ja1/)

署名候補265ファイル、試験資料388ファイルをCT2000X8へ保管し、ハッシュと展開後の署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-style-column-tables-2026-12-04.tsv)

## 2026-12-06の独立Style一覧の入力

独立AppKit文書枠のPatterns・Motifsの行は、クリック、Return、ダブルクリック、右クリックとShift＋F10をAppKitから受け付ける。行の選択と文書操作は共用表から既存処理へ渡す。英語2×の4状態で、Pattern側各99,000画素とMotif側各42,000画素は先行候補と一致した。共有方式でもCopyとDuplicate、Undo／Redoを照合し、Duplicate後のSTPは両方式で全バイト一致した。日本語1×の狭い窓で各一覧と設定面の初回描画からの復旧とスクロールを確認した。[操作と画素](../../local/juce-retirement-dec01/appkit-native-style-table-rows-proof.Fz9jyx/) · [ハッシュと計測](../../local/juce-retirement-dec01/appkit-native-style-table-rows-proof.Fz9jyx/style-rows-comparison.log)

Tempoの取消し・確定、設定での名前変更、履歴・保存を行い、別起動で118.25 BPMと `Heartland Proof` を読み戻した。ダブルクリックでMotifを開き、TransportのPlayから48 kHzで再演奏した。自然停止までの非ゼロ出力は63,729フレーム、描画期限超過と配送欠落は0件で、停止後のピークは0だった。[別起動とCore Audio](../../local/juce-retirement-dec01/appkit-native-style-table-rows-proof.Fz9jyx/native-reopen-transport-en2/)

署名済み実行ファイルは `55498786abb3caf4447f043b21e1f1e3e9cb6ed44c070f733e2d4df2e67d1544`、ZIPは `b9f39d5a94f06d8d113906df9ad0e2e35fb22c7ec7f3266541ca4db6bf1e60d7`。標準160件・比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照とアプリ74オブジェクトの旧部品の直接生成は0件。リンクには `juce_graphics` 18件と `juce_gui_basics` 5件が残る。候補268ファイルと検証資料275ファイルをCT2000X8へ保管し、全ファイルのハッシュと署名を照合した。[候補と監査](../../local/juce-retirement-dec01/appkit-native-style-table-rows-signed.fGlBvH/) · [保管台帳](../../local/external-storage/juce-retirement-native-style-table-rows-2026-12-06.tsv)

## 2026-12-06の独立Variation Compatibilityの入力

候補 `03db6009…` で、独立Pattern文書のVariation Compatibilityの見出し・スクロールバー・セルをAppKitの入力に接続した。編集可能なセルのチェック状態と操作をAXへ公開した。英語2×でMajor Iをクリックして `0x7ffffffe` に変更し、縦横スクロール、Undo／Redoと別起動を確認した。操作前・編集後・スクロール後に見出し各72,800画素と行各124,800画素が先行と一致した。先行・修正候補・共有方式・別起動のSTPは `d260173c323ebe6d34bb17243169dec2caf9fcf07e2122d32819bb0449df00f4` で全バイト一致した。日本語1×で表とフォームの初回描画から復旧した。[画素と保存結果](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/variation-pixel-comparison.log) · [英語の入力とAX](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/matrix-en2/) · [日本語の復旧](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/matrix-narrow-ja1/)

同候補でStyle Designer文書を直接AppKitへ載せ、Bandsと別起動のMotif出力、S4の範囲WAVを照合した。Pattern／Motif本体の入力と専用Variation Choices文書を続ける。[Style Designerの直接AppKit表示](macos-juce-retirement-style-designer-2026-12-02.md#2026-12-06のstyle-designerの直接appkit表示) · [保管台帳](../../local/external-storage/juce-retirement-native-pattern-variation-rows-2026-12-06.tsv)
