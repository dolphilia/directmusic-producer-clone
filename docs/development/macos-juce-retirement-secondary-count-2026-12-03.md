# Secondaryの件数入力

標準Secondaryの件数変更をAppKitのフィールドエディターに接続した。既存Sliderとスピンおよび値の解釈を使い、確定時だけ件数を反映する。AXには編集欄の文字列と、確定したSliderの値が表れる。[実装](../../apps/desktop/src/appearance/SecondaryToolbar.cpp)

先行は `68e60d63…`。署名展開候補の実行ファイルは `93444fee06232d450fb17629897f832a57312b9419d1e483d308b1b9984300b9`、ZIPは `484bc0aea251e80b9c2a41f2e63d1d6f6362fbe4e9377a527059f3eeda3de396`。標準160件と比較159件のCTestが通過した。候補と検証資料のSHA-256、展開アプリの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-secondary-count-2026-12-03.tsv)

- 英語2×の浮動と日本語1×のドックで、スピンの4→5→4、6をEscで取り消し、Returnで7、Tabで8を照合した。下スピンで7に戻して試聴設定を開き、閉じた後も7を保持した。別起動で設定とAXに7が復元した。
- 日本語1×では件数欄の初回サーフェス作成失敗後に同じ操作を完了した。試験後に2×へ戻した。
