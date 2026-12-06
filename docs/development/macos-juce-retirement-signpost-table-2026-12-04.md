# ChordMapのSignpost表の共用化

ChordMapのSignpost表を共用の列、スクロール、行・セルAXへ移した。GroupのボタンとNew Signpostは行に対応する操作部品として維持し、列とセルの罫線、選択、Cadenceの文字をReskiaで描く。既存の編集コマンドとAppKitのコンテキストメニューを呼ぶ。[Signpost表](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [共用表の描画](../../apps/desktop/src/appearance/NativeFixedTable.cpp) · [共用一覧のセル](../../apps/desktop/src/appearance/NativeSelectionList.h)

arm64署名済み実行ファイルのSHA-256は `64d641c7de68b2b1c94fcceddf58f2ccab677cd37316dbf6b5a62c4283244f53`、ZIPは `9947424b6681b60a8f37fa3455a8667d16cba35772510b38a8594230630acb08`。標準160件、比較159件のCTestが通過した。標準の `TableListBox` 直接生成は5から4翻訳単位に減った。描画専用61オブジェクトのJUCEヘッダー参照は0件。リンクには `juce_graphics` 18入力、`juce_gui_basics` 5入力が残る。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-signpost-table-signed.fFs7PR/)

英語1280 pt・2×の `Path Study.pro` の `EditMap.cdp` で、End Signpost、行間のCopy／Paste、Group Aの切替、New Signpost、空のCadence欄からの追加を試した。Undo／Redoと保存を先行 `05981a88…` と照合し、5状態の保存CDPが全バイト一致した。コピーと貼り付け後に別起動し、End Signpostの復元とPasteの無効を確認した。全8状態で表のセルと見出し各114,560画素は一致した。GroupボタンとNew SignpostのAX矩形は一致し、行のAX幅は末尾の空白を含む379 ptからセル幅と同じ358 ptになった。日本語900 pt・1×では初回描画障害から復旧してメニューの取消しを確認した。[試験とAX](../../local/juce-retirement-dec01/appkit-signpost-table-proof.wYh9KK/) · [画素](../../local/juce-retirement-dec01/appkit-signpost-table-proof.wYh9KK/table-pixel-comparison.txt) · [保存CDPのハッシュ](../../local/juce-retirement-dec01/appkit-signpost-table-proof.wYh9KK/saved-comparison.sha256)

署名候補265ファイルと試験資料216ファイルをCT2000X8へ保管し、ハッシュと展開後の署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-signpost-table-2026-12-04.tsv)

## 2026-12-06の独立Signpost表の入力

独立方式の行・セル、見出し、スクロールをAppKitの共用表に接続した。Groupはチェック状態をAXへ公開し、New Signpostはボタンとして配置する。クリック、TabとSpace、矢印によるセル移動、右クリックから既存の編集コマンドを呼ぶ。浮動Propertiesから表へ戻るとき、先行試行では1回目のクリックで窓が前面に戻り、空のCadenceの追加は次のクリックで発生した。AppKit一覧が最初のクリックを受け取るように修正し、1回のクリックで追加と履歴を確認した。[Signpost表](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [AppKit一覧](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm) · [修正前の保管台帳](../../local/external-storage/juce-retirement-native-chordmap-signpost-first-click-trial-2026-12-06.tsv)

英語1280 pt・2×でPathのEnd Signpost、表のCopy／Paste、Group A、New Signpost、空のCadenceの追加、Undo／Redoと別起動を確認した。Group AはTabとSpaceでも切り替え、保存後に取り消してから、表にフォーカスを戻して再適用した。共有方式でGroup AからCadence追加までを再試験した。日本語900 pt・1×では初回描画失敗から復旧し、メニューをEscで閉じて無変更保存を確認した。入力 `Path Study.pro` は `38994adb36f3e0b99da755bf5d81f49ab831b7452df8e66d8cc9ad625fcd42eb`、`EditMap.cdp` は `a32143fc657d703e944b5533f44a83af3e9a6292fbe6ab2423ae015127d2859a`。先行候補と比較した8状態は各114,560画素が一致し、5状態の保存CDPも全バイト一致した。[操作・画面・保存](../../local/juce-retirement-dec01/appkit-native-chordmap-signpost-input-proof.UH1ij5/) · [画素と保存の比較](../../local/juce-retirement-dec01/appkit-native-chordmap-signpost-input-proof.UH1ij5/signpost-pixels-and-saves.log)

Cadence追加後のCDPを演奏用Projectに適用した。48 kHz・2チャンネル・576,000フレームの範囲WAVのSHA-256は先行と同じ `76e9c7864dae53058b391edc8d692e9aa80a9ce322539976187b3c07524f055f`。MacBook Pro内蔵出力のCore Audio callbackではDLS発音、Stop後のピーク0、再演奏を確認した。音響録音と聴取は配布候補の試験に引き継ぐ。[Core AudioとWAV](../../local/juce-retirement-dec01/appkit-native-chordmap-signpost-input-proof.UH1ij5/audio-final/report.json)

署名・展開済みarm64実行ファイルは `ad1f08230d1babf2f5ae515f8cf481a40edb0d4728d840c13c4fd08070237af0`、ZIPは `20fe9400c7e2a67db9205bf7750965617c5910731a2323d7d5adc7f8a055662b`。標準160件、比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照、リンクしたアプリ側74オブジェクトの旧描画への直接参照は各0件だった。リンク入力には `juce_graphics` 18件と `juce_gui_basics` 5件が残る。CT2000X8で候補268ファイルと試験資料261ファイルのハッシュ、展開バンドルの署名を照合した。ChordMap外側のレール、境界の取っ手、Detailsの操作部と文書の埋め込みpeerを引き継ぐ。[候補と監査](../../local/juce-retirement-dec01/appkit-native-chordmap-signpost-input-signed.dMD3DI/) · [保管台帳](../../local/external-storage/juce-retirement-native-chordmap-signpost-input-2026-12-06.tsv)
