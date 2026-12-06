# 通常起動のWave Properties

Wave Propertiesの浮動窓と背景を標準起動からAppKit／Reskiaへ接続した。Wave項目のUndoで選択が消えた状態と、共通Propertiesの空表示をReskiaで描く。[実装](../../apps/desktop/src/Main.cpp)

先行は `b7fdf896…`。署名展開候補の実行ファイルは `57924a165a5b5399483fae590d076016bd8c62d9c132a48784e863f1581f8db6`、ZIPは `95d68814ea68eeb8bd418e40b6a75c997ea1f443907a6392eb4069c4a4e76c34`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料398ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-wave-properties-2026-12-03.tsv)

- `Layer Study.pro` のWave項目から英語2×・日本語1×でF11を押し、Wave・Loopを表示してStart Tick 40を取り消し、25を保存した。Undoで空のPropertiesを画面とAXで確認し、Redoと別起動で25を復元した。日本語1×では窓背景に初回失敗を注入し、復旧後に391×246 pxの診断PNGを採取した。試験後に2×へ戻した。
- 保存SGPは先行と日英候補で全バイト一致し、独立検査では対象の `waih` の開始時刻だけを0→25 tickへ変更した。SHA-256は `3abf6a201b1abc85449bad94e3bbada2f78a0a8d4f24a1da4b7d812e29d0d767`。
- 0〜6,144 tickの範囲WAVは先行と候補で全バイト一致し、ステレオ16-bit・48 kHz・192,000フレームだった。SHA-256は `59d3b236d75059982bd91ec4f384838851708af167aac0f50d7e5c74f3a3ede7`。48 kHzのCore Audioで初回10,483フレームのWave出力と再演奏を確認し、両Stop後のピークは0だった。
