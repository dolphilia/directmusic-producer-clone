# 横Sequenceの見出しとAppKitの全窓診断PNG

横Sequence Partの見出し、楽器名、Band actionsと鍵盤ズーム、CC見出しの背景を専用Reskia面へ移した。折りたたんだPartには同じ音符データから小さな音符を描き、拍線・範囲・位置線も同じ面で描く。既存のホストから選択・開閉・ズームを受け、押下、無効、フォーカスを表示に反映する。

先行の実行ファイルは `3af77b67dca083b0a40be3dacf08cbc6bcd0129d55fe5495f9c2ac3b90e0f529`。署名済みZIPから展開した候補は `be2e14331b86e15ad6a9b39b8533f4104a1358ae75676f5bc23c9a8604c8eead`、ZIPは `87aa4004fa52e2b6b824b1a2a205c7bf1261c8d16e320cb6f6708ec50c7c006f`。標準160件と比較159件のCTestが通過し、作業先と保管先で候補257ファイルと証拠431ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-sequence-appkit-diagnostic-signed.W1eidi/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-sequence-appkit-diagnostic-2026-12-03.tsv)

`Meter Groups.sgp` の鍵盤を拡大・縮小し、Partの開閉とCCの操作を確認した。展開中の楽譜部分648,000画素、Band actions 1,216画素、開閉ボタン1,088画素が先行と一致した。鍵盤ズームはスクロールボタンと同じ描画を使い、拡大・縮小ボタンの2,048画素で各成分の最大差は43だった。折りたたんだ状態では先行標準候補で見えなかった音符を確認した。入力ProjectとSGPは開閉操作の前後で全バイト一致した。[操作と画素比較](../../local/juce-retirement-dec01/horizontal-sequence-appkit-diagnostic-accepted.be2e1433/signed/values.txt) · [折りたたみ状態](../../local/juce-retirement-dec01/horizontal-sequence-appkit-diagnostic-accepted.be2e1433/signed/meter-candidate-sequence/)

標準の全窓 `--snapshot` はAppKitの現在の内容を取得する。従来のJUCEのコンポーネント画像を合成する呼び出しは比較構成に残した。画面では表示されるメイン窓やツールバーの下地を診断でも合成し、各ビューの可視領域を適用した。`Windows Focus Baseline.pro` のDenseStripsとVelocityを重ねて後者を前面にし、移動・最小化・復元・全閉鎖を照合した。[診断と実画面](../../local/juce-retirement-dec01/horizontal-sequence-appkit-diagnostic-accepted.be2e1433/signed/)

英語2×では標準の共有peerとAppKit子文書の両方式で、ツールバーの空白41,040画素が実画面と一致した。診断PNGの作業領域2,888,160画素では各RGB成分の最大差が共有peerで10、AppKit子文書で2だった。ステータス行の最大差は両方で10だった。全窓には、この比較範囲外にも画素差が残る。日本語1×では1,280×800 pxのPNGを取得し、作業領域の初回サーフェス障害を発生させた後に子窓を操作できた。[倍率・実画面との差](../../local/juce-retirement-dec01/horizontal-sequence-appkit-diagnostic-accepted.be2e1433/signed/values.txt)

Velocityの48 kHzのCore Audio再生、ズーム、停止を確認した。停止時点まで37,168の非ゼロフレームを記録し、停止後のブロックは無音だった。音声処理の期限超過と監視・経路・外部コールバックの欠落は0件だった。[音声の記録](../../local/juce-retirement-dec01/horizontal-sequence-appkit-diagnostic-accepted.be2e1433/signed/signed-standard-overlap/)

横Timelineの内蔵Patternに残る表示、位置線の旧下地、ほかの画面を含む診断合成の最終照合を引き継ぐ。
