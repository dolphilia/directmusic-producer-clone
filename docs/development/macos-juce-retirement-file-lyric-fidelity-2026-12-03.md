# File DetailsとLyricの時刻欄

File Detailsの読み取り専用パスをAppKit、見出しと日時・サイズをReskiaへ移した。長いパスはファイル名が見えるよう末尾を表示し、選択とコピーはパス全体を扱う。Lyric PropertiesではStart TimeとBelongs Toの5欄を共用のAppKit数値入力へ移し、枠とスピンをReskiaで描画した。[File Details](../../apps/desktop/src/editors/FilePropertyDetails.h) · [Lyric Properties](../../apps/desktop/src/editors/ProducerProperties.cpp)

両変更を含む署名展開候補の実行ファイルは `09f9ac575df1f6858ad171942186e1d88d7989591b8d69855a40045daaf75576`、ZIPは `6eb0bbd0bf13aab58237c58838ee492cafe130b59e8f6e5cdc04ae6329328d8d`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料402ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-file-lyric-fidelity-2026-12-03.tsv)

- `Meter Study.pro` の `Meter Sequence.sgp` で、英語2×の先行 `1116b667…` と候補、日本語1×の候補を比較した。Designの絶対パスの末尾と全体コピー、Deleteと文字入力後の保持、1268 bytesと日時、Runtimeの相対パス `../RuntimeFiles/Meter Sequence.sgt` と未生成の日時・サイズを確認した。英語2×の `Container ToolGraph Proof.pro` で、参照のDesign・Runtime・Cache、パス全体のコピーとContainer一覧へのフォーカス復帰を照合した。入力ファイルは試験前後で一致した。
- `Event Track Study.pro` の `Segment1.sgp` で2件目の歌詞を選び、初期Tick 1、Escでの取消し、Returnで5、上スピンで6、TabでBelongs To Bar、Belongs To Beatの2→3、Undo／Redo、保存と別起動を確認した。英語2×の先行 `a354a16d…` と候補、日本語1×の候補のSGPは全バイト一致し、独立RIFF解析で物理3,846 tick・論理4,608 tickと単一の `lyrh` の変更を確認した。
- 英語2×で変更した歌詞を別起動から再生し、先行と候補で3,846 tickの `Lyric B` 通知、48 kHzのCore Audio、DLSの360,000フレームと自然終了、終了時ピーク0を照合した。外部コールバック欠落・描画期限超過・ルーティング欠落は各0件だった。
- 日本語1×でFile DetailsとLyricの初回サーフェス作成失敗からの復旧を確認し、試験後に2×へ戻した。
