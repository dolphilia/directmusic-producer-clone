# 外部Style参照のProperties

外部Style参照のMeasureをAppKitの入力へ移し、StyleとMeasureのラベルをReskiaで描く。参照候補、拍位置の解釈、スピン、文書への変更と履歴は既存の処理を引き継ぐ。[実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `36cc2909…`。署名展開候補の実行ファイルは `2192b6ed39c1e226f865817727bb8f345b095d324339400a941fee672978b1d3`、ZIPは `75700446d637961447cb34c0b686b0555a144d8f2d2d191432675e921024717a`。標準160件と比較159件のCTestが通過し、保管先で候補と試験資料のハッシュ、展開アプリの署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-style-reference-properties-2026-12-03.tsv)

`S4 Integration.pro` の `External.sgp` を開き、英語2×と日本語1×で `Relative Style` の一覧とMeasureの入力をEscで取り消した。Returnと上向きスピンの両方でMeasure 2へ移し、Undo／Redo、保存と別起動を照合した。英語2×で診断PNGを採取し、日本語1×では初回失敗から復旧した。独立RIFF検査では `sttr/strf/stmp` の時刻だけが0→3,072 tickへ移った。保存SGPは日英と先行で全バイト一致し、SHA-256は `a729b83895e1e003ce51453c7273365d30e05c92c0bf8e4c8cf324c930be648f`。

保存したProjectの別起動で、通常操作から `External` を内蔵スピーカーの48 kHz Core Audioで再演奏し、即時停止後のピーク0を確認した。候補と先行の外部コールバック欠落、描画期限超過、ルーティング欠落は各0件。通常のExport Audioで0〜6,144 tickを出力し、48 kHz・ステレオ・16-bitの192,000フレームは先行と全バイト一致した。WAVのSHA-256は `6f55aece3a2ecd9e53c0daaa3b1685acf2527fe1c0f4e5c89ac73b79a132f25f`。
