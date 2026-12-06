# DLS Collection内のWave横スクロールバー

2026-11-30。DLSのWave横バーを共用 `NativeScrollbar` に接続し、矢印・レール・つまみを固定Reskiaで描いてAppKitの専用面に提示した。サンプル位置・拡大とAXの操作は従来のDLS入力ホストを使う。拡大や窓幅変更で、通知なしに設定する可視範囲もつまみに反映する。[DLSの接続](../../apps/desktop/src/editors/DlsEditor.cpp)

## 候補と起動

先行の展開arm64は `6d503eb83fb6a3e6f4b3b2da12f4ac411bd7cff3e92990718b221226a09a52ba`。今回の展開arm64は `5a29d135ca8d499ea70d814e1fd740856f61b5536ca5a51c3b7a971b908a2281`、アドホック署名ZIPは `80eb2290d62c06db5e8e1b6d4ba42a44a92737d9872fe11886d4aa99ecbc5ffc`。固定Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。空の場所に展開し、arm64と署名を照合した。標準Releaseの全160 CTest、従来構成の全159 CTestが成功した。

`S3 Study.pro` のSHA-256は `9ffee4cff5fbeac5b57e8e60c772f98826a62245b5c5bca040ba017b201b30c3`、`S3 Collection.dlp` は `c1f75cdb568db07e63ee5ff72aa58d09b704a032612b326c719bd0d14a6ab5be`、英語設定は `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`。別作業コピーを英語2×で開き、`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を各1に設定した。応答しない機器列挙を省く診断ライブラリを試験起動だけに指定した。

## 操作・保存・復旧

Treeから `S3 Collection.dlp` のWavesを展開し、内包サンプル `Tone` をReturnで開いた。1280 ptで全体表示の無効状態、2段の拡大、右矢印、ページ送り、つまみの押下と左ドラッグ、縮小を比較した。AXの開始サンプルは両候補で `0 → 0 → 0 → 1 → 275 → 223.744 → 0`、横バーの63,600画素は8状態で一致した。900×610 ptでは `0 → 0 → 0 → 1 → 180 → 98.7741 → 99`、40,800画素が同じ8状態で一致した。拡大後の余白を含む可視範囲も保持した。

Instrument 1からRegion `C5 to E5` へ切り替え、Sustainを100.0%から80.0%へ編集した。Undo／Redoと保存を照合し、保存DLPは先行候補と全バイト一致した。SHA-256は `1512c2f031a06e9f1018a80b06e082219036eb26f834a5833671c93aa5d6e840`。別プロセスで同じRegionを開き、80.0%を確認した。全窓PNGは `f3b513b42e7e2560bca148f4670605c1c8a824997614aeec3e113f6972d50d05`。

`PRODUCER_SCROLLBAR_SURFACE_FAILURE=initial` でWave入口のAppKit状態表示をログに記録し、右矢印・ページ・ドラッグとRegionへの復帰を再実行した。回帰試行の入力ファイルは全バイト保持した。対象バーの `Scrollbar track` と `Scrollbar buttons` の旧描画は新候補の同じ操作で出なかった。DLS波形本体は現在も旧描画ブリッジの計測対象で、Instrumentの縦ビューポートのバーは別の台帳状態として残る。

証拠は外部ディスクの `scratch/juce-retirement.ve8TlH/`。候補・テスト・画素集計は `dls-wave-scrollbar-native/`、操作は `dls-wave-scrollbar-accept.zsh` と `dls-wave-scrollbar-narrow.zsh`。比較・復旧・別起動のAX、画像、保存物は `dls-wave-scrollbar-{ref-2,final,reopen,initial,narrow-ref,narrow-final}/`。[DLS Instrumentの先行受入](macos-juce-retirement-dls-instrument-2026-11-30.md)
