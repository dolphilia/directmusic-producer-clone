# Bandイベントの名前と時刻

浮動Band Propertiesにある埋め込みBandの名前、Start Time、Belongs ToをAppKit入力に切り替えた。見出し、数値欄の枠と上下スピンをReskiaで描画し、存在するBandイベントの編集・履歴に接続した。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `4a848de9…`。署名展開候補の実行ファイルは `744494884a9fa114feb9c008f95e1d837655d2bde35ef29d15f07c71d076a5e2`、ZIPは `c0abfb4ad1c328f73ed83c125afb4d05708d444653d23b051a2fcd20531cac7b`。標準160件、比較159件のCTestが通過した。保管先で候補253ファイルと試験資料178ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-band-event-2026-12-03.tsv)

- `Band Study.pro` のBands行から `Band0` を選んだ。英語2×で名前の編集・Esc・確定、日本語1×で実IMEから `日本語` の確定を確認した。Start Timeの初期Tick −1を−4へ変更すると、確定後は先行と同じく前の拍の764 tickと表示した。上スピンで765、TabでBelongs To Bar、Belongs To Beatの4→3を照合した。
- Undoで入力SGPへ戻り、Redo・保存と別起動で物理2,301 tick・論理1,536 tickを確認した。独立RIFF検査でBand名と `bd2h` だけが変化したことを確認した。英語の保存SGPは先行と全バイト一致した。日本語1×では初回描画失敗から復旧し、元の入力ソースと2×へ戻した。
- 日英の候補と先行から48 kHzのCore Audioで再演奏し、発音、Stopと無音、外部コールバック欠落・描画期限超過が各0件であることを確認した。0〜6,144 tickの範囲WAV3本は全バイト一致し、ステレオ16-bit・48 kHz・192,000フレームだった。WAVのSHA-256は `4b89cd0f35bc7614ea3c73e06bbd774142200e25b022004a6e368a21202cd3ae`。
