# 浮動Propertiesと共用タブページの背景

浮動Propertiesの窓とページの背景を、入力部品の背後に置くAppKit／Reskia面へ移した。ページの矩形とタブの有無は既存の画面状態から取得する。File Details、Container参照とSegment Triggerの共用ページは、JUCEの描画型に依存しない `paintPropertyPage` を使う。[共用ページの描画](../../apps/desktop/src/appearance/PropertyFrame.cpp) · [Propertiesの配置](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `8436f648…`。署名展開候補の実行ファイルは `05418ed301c9dab07151450cf24815a05e3f0b7834287b8330a56943305ed52c`、ZIPは `cd22564181e8f0b406cc55a317fd580fbd62ef354cd3aa7b670860725e622c46`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料248ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-properties-background-2026-12-03.tsv)

- 英語2×でBandイベントとLyricを別起動した。Bandのページ背景とLyricの窓背景に初回描画失敗を注入し、入力と再表示を確認した。Bandの2,301／1,536 tickを復元して48 kHzで再演奏・Stopした。Lyricは3,846 tickの通知と自然終了を確認した。双方の再演奏で外部コールバック欠落と描画期限超過は0件だった。
- Bandの背景変更前後をsRGBに変換して比較した。Propertiesの内側465,888画素が一致した。枠とタイトルを含む全672,400画素では4,648画素に差があり、最大RGB差は5だった。
- File Detailsは英語2×・日本語1×でDesignとRuntimeを開き、長いパスを全バイト一致でコピーした。Runtime欠落時の情報と、読取り専用欄でDeleteと入力を試した後の素材の保持を確認した。日本語では共用ページの初回描画失敗から復旧し、試験後に2×へ戻した。
- 英語2×で浮動Container参照のDesignとCacheを表示し、Keep変更とUndoを確認した。Segment Triggerでは英語2×のモーダルでSegment・Style・Motifの選択とEscを確認した。共用背景の初回失敗後も操作でき、入力素材を保持した。
