# 横CCの見出し・開閉部品と要約

2026-12-03（日本時間）。横SequenceのCC見出し、開閉ボタンと追加レーンの開閉印、閉じた要約をReskiaへ移した。要約の文字、選択範囲と背景を同じ面に組み立て、位置線はその面の画素を反転する。CCの展開、曲線の編集とAXは既存の座標と入力を使う。[横CCの描画と入力](../../apps/desktop/src/editors/Timeline.cpp) · [要約の描画](../../apps/desktop/src/sequence/SequenceScene.cpp)

先行のarm64実行ファイルは `0a38dc9009c2b7134a0959e4b2f77edc6a22df8359d2806b152abc10c450d755`。署名済みZIPから展開した今回は `5c5f2b0e882efc8a52219eaafe483df88319d404fe50b52349c6cb04dea2e920`、ZIPは `1b4008e82dd1732b9a57849fa9c1498c7723e6324ffc78ecb84409eca3a06626`。標準160件と比較159件のCTestが通過し、CT2000X8への転送前後で候補257ファイルと証拠142ファイルを照合した。[候補](../../local/juce-retirement-dec01/horizontal-controller-summary-signed.nWnJiD/) · [保管台帳](../../local/external-storage/juce-retirement-horizontal-controller-summary-2026-12-03.tsv)

英語1280 pt・2×で `Curve Proof.sgp` を開き、PBendとExpressionの表示、折りたたみと再展開、曲線のドラッグ・Esc、履歴、保存と別起動を照合した。開閉ボタンと追加レーンの開閉印の採取範囲は先行と全画素一致した。開いた見出しで4階調を超えた差はPBendの425画素とExpressionの503画素、閉じた要約の比較範囲では517画素だった。[英語の操作](../../local/juce-retirement-dec01/horizontal-controller-summary-accepted.5c5f2b0e/signed/edit/) · [画素比較](../../local/juce-retirement-dec01/horizontal-controller-summary-accepted.5c5f2b0e/proof-values.txt)

日本語1×で初回の面作成を失敗させ、再描画後に開閉した。保存SGPと0〜6,144 tickの範囲WAVは先行と全バイト一致した。閉じた要約のまま48 kHzのCore Audioで再生し、1,655 tickで45,710の非ゼロフレームを記録した。即時停止まで、音声処理の期限超過と監視・経路の欠落は0件だった。[日本語と復旧](../../local/juce-retirement-dec01/horizontal-controller-summary-accepted.5c5f2b0e/signed-ja/ja-controls/) · [閉じた状態での再生](../../local/juce-retirement-dec01/horizontal-controller-summary-accepted.5c5f2b0e/signed/audio/)
