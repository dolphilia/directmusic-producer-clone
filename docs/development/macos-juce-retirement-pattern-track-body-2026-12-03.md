# 内蔵Pattern TrackのPatternタブ

浮動Pattern Track PropertiesのPatternタブを、AppKitの名前入力とReskiaのラベル・拍子ボタンへ接続した。拍子ボタンは既存の音符・連符描画を使い、Lengthと拍子のダイアログ、名前の編集と履歴は既存の処理を使う。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `57924a16…`。署名展開候補の実行ファイルは `e1998a96062899a1e27875e25c26190813d6568639abfd15251988573e66ef87`、ZIPは `eee6a70539dac1b68984df4e4727441d242a5d8c44823bd92e828dd4523042e1`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料254ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-pattern-track-body-2026-12-03.tsv)

- `Project2.pro` の内蔵Patternで、英語2×・日本語1×の名前入力とEsc、LengthとのTab／Shift＋Tab、4/4・4グリッドの拍子窓を開いて取り消す操作を確認した。英語2×で診断PNGを採取し、日本語1×で本文の初回描画失敗と復旧を確認した。
- 英語2×・日本語1×・先行で `Pattern Track Proof` を確定し、Undo／Redo、保存と別起動を照合した。別の日本語1×試行では実際の日本語IMEで「日本語」を変換・確定し、別起動で復元した。試験後にABCと2×へ戻した。独立RIFF検査では `pttn/UNFO/UNAM` だけが変わった。英語名の保存SGPは3件ともSHA-256 `a7d28b2081ba0bdf3bb6fff25ffe9238283ba0a44689376f16be052a7be91412` だった。
- 0〜6,144 tickの範囲WAVは先行と3件の候補で全バイト一致し、ステレオ16-bit・48 kHz・203,689フレームだった。SHA-256は `0878e8d66a88bc69ab106abb23718d093ab25549932be0f14167153fa8dbdb4e`。英語候補の48 kHzのCore Audioで発音・Stop・再演奏を確認し、両Stop後のピークは0だった。
