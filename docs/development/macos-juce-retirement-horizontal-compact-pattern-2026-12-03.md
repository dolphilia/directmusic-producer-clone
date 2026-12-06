# 横Timelineの内蔵Pattern要約

折りたたんだ内蔵Patternの見出し、開閉ボタン、拍・Gridの線、音符と反復を示す網掛けを、横Timelineの専用Reskia面で描く。比較構成と共通の音符・反復計算を使い、表示Variation、選択状態と音符色を引き継ぐ。要約内の位置線も同じ面で反転する。

先行の実行ファイルは `be2e14331b86e15ad6a9b39b8533f4104a1358ae75676f5bc23c9a8604c8eead`。署名済みZIPから展開した候補は `0c4aa3f3d1126198e10e6cfc5ff0ddb04ef90dbe5ffc994a910422d43d29e713`、ZIPは `e2ec3e59bcdac377afd4d4192beb7fd4d859a926ea153b0712feb100a2c702bd`。標準160件と比較159件のCTestが成功し、保管先と作業先で候補257ファイルと証拠156ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-compact-pattern-signed.C3luDk/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-compact-pattern-2026-12-03.tsv)

英語1280 pt・2×で `Embedded.sgp` と `DenseStrips.sgp` を開いた。要約を展開して元に戻し、操作前後でProjectとSGPが全バイト一致した。拍線と反復音符の位置を照合した。見出しの文字と網掛けの濃さには差があり、音符・拍線・網掛けを含む各61,320画素では各RGB成分の最大差は順に15と16だった。展開後の候補で内蔵Patternのトラック選択を再試験した。[表示と開閉](../../local/juce-retirement-dec01/horizontal-compact-pattern-accepted.0c4aa3f3/matrix/) · [画素比較](../../local/juce-retirement-dec01/horizontal-compact-pattern-accepted.0c4aa3f3/pixels.txt)

`Embedded.sgp` を閉じた要約のまま48 kHzで再生した。672 tickで20,992の非ゼロフレームを記録した。即時停止後のブロックは無音で、期限超過と監視・経路の欠落は0件だった。展開したVar Switch Point、Pattern CC、Variationと楽器欄を継続する。[署名候補の実機再生と停止](../../local/juce-retirement-dec01/horizontal-compact-pattern-accepted.0c4aa3f3/signed/harmony-candidate-pattern/)
