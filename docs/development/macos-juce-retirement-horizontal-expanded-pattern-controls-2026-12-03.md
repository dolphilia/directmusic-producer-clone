# 展開した内蔵PatternのVariationと楽器欄

横Timelineの内蔵Patternを展開したときの見出し、開閉とVariation 32個、Variation Choices、楽器欄・Band actions、鍵盤ズームとピアノロールの下端を専用Reskia面に移した。各部品の位置と操作、選択・押下・無効・フォーカスを既存のホストから取得する。Variation Choicesの別の子窓は従来の入口から開く。

先行の実行ファイルは `1769ae66cf26f5a56a1bdc42d2b6d6bdccda602efdd3177a412690c70a3a7b17`。署名済みZIPから展開した候補は `425ac10f0e3c002c36b0d76d16d4c333507e9ba0ad2c11f32904d7ab429282c2`、ZIPは `114ad9f6cca97d9d0041f0a96fa3737cc4cecaebb89c1dacb06362a3224814fb`。標準160件と比較159件のCTestが通過した。保管先と作業先で候補257ファイルと証拠349ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-expanded-pattern-controls-signed.W4KsXJ/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-expanded-pattern-controls-2026-12-03.tsv)

英語2×の `Embedded.sgp` でVariation 1〜32のAXと鍵盤ズームの往復、Variation 1の切替とUndoを確認した。Variation Choicesを開いて32行を確認し、閉じるボタンでピアノロールへ戻った。元のProjectと文書の入力を保持した。画面では展開したピアノロール419,100画素とBand actions 1,216画素が先行と一致した。通常時のVariation帯では39,296画素のうち4階調を超える差が4,029画素あり、字形とボタン内部の描画に差があった。鍵盤ズームの最大成分差は43だった。[通常・切替・復帰](../../local/juce-retirement-dec01/horizontal-expanded-pattern-controls-accepted.425ac10f/signed/signed-palette/) · [画素比較](../../local/juce-retirement-dec01/horizontal-expanded-pattern-controls-accepted.425ac10f/values.txt)

同じ候補でVar Switch PointとVariation無効化の編集を再試験し、保存・Undo／Redo後のSGPが先行と全バイト一致した。日本語1×では初回サーフェス障害後に開閉とメニュー操作を確認した。位置線の旧下地、ドラッグ中のバッジ、操作から可視更新までの計時を引き継ぐ。[保存と初回復旧](../../local/juce-retirement-dec01/horizontal-expanded-pattern-controls-accepted.425ac10f/signed/)
