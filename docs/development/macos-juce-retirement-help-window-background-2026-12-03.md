# Helpの背景と操作部

2026-12-03（日本時間）。Help窓の背景と「隠す／表示」「戻る」「進む」「印刷」「A−」「A＋」を1枚のReskia面で描く。操作とAXは既存のボタンが扱う。ボタンの押下とフォーカスが変わった場合はその矩形を無効化する。[背景と操作部の描画](../../apps/desktop/src/appearance/HelpWindow.cpp)

先行のarm64実行ファイルは `dfa81905415aa43fd24c88d2c4449b17248e6eae91f86ab09c1ff25e4ee7930f`。署名済みZIPから展開した今回は `debdc357fbe5a446379ad81d4cab401bbb897e469b2205751038b77e795dcb1b`、ZIPは `96686c984792c8e646954e36eb0db4001b96c79aab73daa4607752ff1c434747`。標準160件と比較159件のCTestが通過した。CT2000X8への転送前後で候補257ファイルと証拠210ファイルを照合した。[候補](../../local/juce-retirement-dec01/help-window-background-signed.QBC6tl/) · [保管台帳](../../local/external-storage/juce-retirement-help-window-background-2026-12-03.tsv)

`Count Study.pro` のHelpで英語2×と日本語1×を照合した。各ボタンのAX矩形は先行候補と一致した。履歴の最新位置、拡大上限、縮小下限で対応するボタンが無効になることを確認した。ナビゲーションを隠して再表示し、記事リンクのキー操作、履歴の位置復元、印刷プレビューの取消し、文書への復帰を再試験した。試験前後のProjectの入力ファイルは一致した。[操作と画素の集計](../../local/juce-retirement-dec01/help-window-background-accepted.debdc357/proof-values.txt)

診断PNGと実画面の上端の余白と本文横の隙間は一致し、ボタンの帯の差は英語89,776画素と日本語22,444画素で最大1階調だった。実画面ではタイトル直下に1 ptの境界線が見える。先行候補との比較ではボタンの帯で4階調を超える差が英語1,715画素、日本語547画素あった。英語2×は初回障害から復旧し、日本語1×は2×に切り替えた際に前フレームを保持し、1×へ戻って再描画した。[英語の証拠](../../local/juce-retirement-dec01/help-window-background-accepted.debdc357/signed-window-en2/) · [日本語の証拠](../../local/juce-retirement-dec01/help-window-background-accepted.debdc357/signed-window-ja1/)
