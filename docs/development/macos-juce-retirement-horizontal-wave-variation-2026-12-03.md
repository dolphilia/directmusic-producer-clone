# 横WaveのVariationと折りたたみ表示

横TimelineのWave Partで、見出し、Variation 1〜32と一括切替、レイヤー名・ズーム・開閉と折りたたんだ波形行を専用Reskia面に接続した。配置と操作は既存のTimelineが扱い、折りたたんだ行とVariationの周囲でも、再生位置線は同じ面で背景色を反転する。Music TimeとClock Timeの配置は従来のデータを使う。

先行の実行ファイルは `6b8e2c59565ac4c101e4af04902ab7465e2dc31726379bfc113c9720e7141df4`。署名済みZIPから展開した新候補は `3af77b67dca083b0a40be3dacf08cbc6bcd0129d55fe5495f9c2ac3b90e0f529`、ZIPは `c66b9b4b4fe19b77165096586007e430d71b81169c74651145b465c43cfc07dd`。標準160件と比較159件のCTestが通過した。保管先と作業先で候補257ファイルと証拠401ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-wave-variation-signed.QjWFBL/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-wave-variation-2026-12-03.tsv)

英語1280 pt・2×で `00 Integrated Segment.sgp` のVariation 1を切り替え、Undoで表示を戻した。レイヤーを拡大・縮小し、Wave Partを折りたたんで再展開した。開閉ボタンは1,088画素が一致し、展開中のレイヤー本体は125,160画素が一致した。Variation 1の比較では1,024画素のうち52画素で4階調を超える差があった。折りたたみ時の拍線を修正した後は、波形を含む65,560画素で各RGB成分の最大差が2になった。[表示と画素比較](../../local/juce-retirement-dec01/horizontal-wave-variation-accepted.3af77b67/pixels.txt)

Music TimeではClickのドラッグをEscで取り消し、確定後に2,304→3,072 tick、長さ768 tickを確認した。日本語の `Layer Host.sgp` のClock TimeではChimeの減衰を0→−6.15 dBへ変更した。両素材でUndo／Redo、保存と別起動、参照先のWave Propertiesを照合した。独立RIFF読取では変更対象が各1件の `waih` に限られ、最終SGPは従来の比較値と全バイト一致した。0〜6,144 tickの範囲WAVは双方とも48 kHzステレオ・192,000フレームで、編集前後それぞれ先行候補と全バイト一致した。[編集と別起動](../../local/juce-retirement-dec01/horizontal-wave-variation-accepted.3af77b67/signed/edits/) · [RIFFとWAV比較](../../local/juce-retirement-dec01/horizontal-wave-variation-accepted.3af77b67/signed/pcm-and-chunks.json)

折りたたんだ `00 Integrated Segment.sgp` を48 kHzで再生し、1,278 tickで39,934の非ゼロフレームを記録した。即時停止後は2,605 tickを記録した。音声処理の期限超過と監視・経路の欠落は0件だった。TreeからのWaveドロップでは波形側の配置プレビューを専用面で描く。ポインターに添うバッジと重なりの追試は、残る位置線と共に継続する。[実機再生と停止](../../local/juce-retirement-dec01/horizontal-wave-variation-accepted.3af77b67/signed/wave-music-candidate-audio/)
