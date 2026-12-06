# 共用Properties行と標準リンクの照合

標準の共用Properties行で、候補のない行にも作っていた比較用の `juce::ComboBox` と、専用Curveパネルに移行済みの未使用チェックを外した。候補がある行だけ `ProducerClassicComboBox` を使う。ラベル面を共用化し、ProjectのNameとProject Fileなどの読取り値をAppKitへ移した。[共用行](../../apps/desktop/src/editors/ProducerProperties.cpp)

| 対象 | 署名・展開したarm64実行ファイルのSHA-256 | ZIPのSHA-256 |
| --- | --- | --- |
| 共用行の整理 | `f45aca8b5ae1fd111da24d79753bec6847d3cb63e5095ca020ddbba09e9cf016` | `e9ce2d6f390b0e3e0e1e13a864f462e5c74b65934deb7c4a04310107cdcb22c9` |
| 読取り欄と監査 | `ac290e740ab2142d39cd89d23513f741987969b977d7d9d40c040ca671dcb1a7` | `22e68fb68a8e4156aceb4bdd6998eeb155387c9d9a7b9a036f8ab7268e9fbb65` |

両候補で標準160件と比較159件のCTestが通過した。展開アプリの署名、候補、画像とハッシュを保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-property-row-audit-2026-12-03.tsv)

- `Curve Proof.sgp` のPBendの「開始値の取得元」を英語2×と日本語1×で開き、Esc、現在値からの確定、履歴、保存と別起動を再試験した。独立RIFF検査で `seqt` のフラグが1から3へ変わり、保存は先行と全バイト一致した。日本語1×では欄と一覧の初回失敗から復旧した。`Velocity Arrangement.sgp` のParameter Curveでも、スクロール先のStart ModeからStart From Currentを確定し、形状・端点・時刻を保持して `prcc` のフラグだけが0から1へ変わることと、別起動を確認した。
- `Project2.pro` のProject Propertiesで日英のNameとProject Fileを確認した。Project File欄にキー入力を送っても、表示値とProjectの全ファイルを保持した。英語2×で診断PNG、日本語1×で見出し面の初回失敗からの復旧を確認した。

デバッグ切替 `PRODUCER_RESKIA_TRACE=1` の通常操作で、PBend Propertiesを開いたプロセスに `Labels`、`Text field background`、`Text field outline` のJUCE描画が記録された。移行済みの読取り欄の操作では同じ3経路を観測しなかった。ログには描画の種別を記録する。[診断の実装](../../apps/desktop/src/appearance/ProducerLook.cpp)

監査では標準候補のCMakeリンクコマンドを使い、出力先を変えてリンクマップを生成した。署名済み展開実行ファイルと監査用の再リンクで `__TEXT,__text` のSHA-256はともに `ffa9aae51a8910b43ddd655f3b4816fcfff7b2cd519e520072f13f35d3e8715b`。コマンド上のJUCEモジュール別の入力を全ファイル数で数えると、`juce_graphics` は組版・画像コーデックを含む18、`juce_gui_basics` は5、`juce_audio_processors_headless` は3。`juce_gui_extra` とGUI付き `juce_audio_processors` の入力は0。未stripの展開候補には `juce::Graphics`、`juce::ComponentPeer`、`juce::Component`、`juce::AlertWindow` を含むシンボルがある。描画専用の `producer_sequence_raster` の31オブジェクトのコンパイル依存では、JUCEヘッダーは0件だった。[リンクマップ・シンボル・コンパイル依存の保管先](../../local/external-storage/juce-retirement-property-row-audit-2026-12-03.tsv)
