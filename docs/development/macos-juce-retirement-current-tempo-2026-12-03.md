# Current TempoのAppKit入力

TransportのCurrent Tempoを共用のAppKit数値入力とReskiaの枠へ移した。入力の小数点と桁数、確定、フォーカス移動と再生中の無効状態を既存のTempo編集に接続した。共用数値入力のイベント監視も上下キーによるスピンの指定を使うよう揃えた。[Current Tempo](../../apps/desktop/src/Main.cpp) · [共用入力](../../apps/desktop/src/appearance/PropertyNumberInput_mac.mm)

先行は `6458086d…`。署名展開候補の実行ファイルは `a92e28548954536476f95e9ea17e5bf973e4c9b4d3fb61d6e3f4c94ace656473`、ZIPは `2393dfdb01357d12cdffdb8ad73cbd9f4a656bfa2c8a51270f6e65727b4eec31`。標準160件、比較159件のCTestが通過した。保管先で候補253ファイルと試験資料102ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-current-tempo-2026-12-03.tsv)

- `Meter Study.pro` のCurrent Tempoで英語2×・日本語1×の入力、編集中の上矢印、Escで120への復帰、Returnで131.25 BPMの確定、Tabで上スピンへの移動を確認した。保存と別起動後の `Meter Boundary.sgp` は先行・候補3件で全バイト一致した。SHA-256は `29dd4e990d911f1e2295ecc69d1530527ffc522015f0a5c1d4b4904ac6e12af8`。
- 日英とも別起動後に131.25 BPMで開始し、48 kHzのCore Audio、非ゼロ出力、外部コールバック欠落0件、再生中の入力欄とスピンの無効表示を確認した。日本語1×で初回描画失敗から復旧し、試験後に2×へ戻した。
