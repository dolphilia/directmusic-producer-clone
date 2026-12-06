# Motif BoundaryのAppKit本文

2026-12-05。段階4・6b。MotifのBoundaryをSegmentと共用するReskia描画とAppKit入力で浮動窓に直接載せた。MotifとLoopの本文の原点、見出し、タブと縦スクロールを調整した。標準構成から旧Motifフォームを外し、比較構成では同じ値変換と文書更新を使う。[共用Boundary本文](../../apps/desktop/src/editors/NativeSegmentBoundaryProperties_mac.mm) · [MotifとLoopの本文](../../apps/desktop/src/editors/NativeMotifProperties_mac.mm) · [文書への接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

再展開した署名済みarm64実行ファイルは `6b125dbdec62d8e655bb403a92e3491e53463401cd6c28fbf5b2d6ecfcb454f3`。同じ候補で標準160件と比較159件のCTestが通過し、再リンクと描画専用139オブジェクトを照合した。[候補とリンク監査](macos-juce-retirement-native-pattern-track-pattern-2026-12-05.md)

- `Motif Workflows.pro` の `accordion` で、既定境界の継承、Align to Beat、Play Marker、Escとフォーカス復帰、Undo／Redo、保存と別起動を日英で照合した。全3タブの埋め込みpeerは0件だった。英語の診断画像は先行の同じ領域の269,008画素に対してBoundaryで8,096画素、Motifの数値フォームで2,556画素に差があった。初回作成と倍率変更の障害から復旧後、境界を保存した。[英語](../../local/juce-retirement-dec01/appkit-native-motif-all-tabs-proof.tsNsvV/accepted-boundary-en/) · [日本語](../../local/juce-retirement-dec01/appkit-native-motif-all-tabs-proof.tsNsvV/accepted-boundary-ja/)
- 保存STPは日英と先行で `063d6cd98256155e767b5c04a221c9fe7ded75086445600045ce646bd5789b6b` で一致した。独立RIFF検査では対象Motifの `mtfs` の境界フラグだけが4096から17126400に変わった。Play Markerを通る0〜6,144 tickの範囲WAVは先行と `e99730467e0f3bde8184d3eb88632a902f1016ae378d92502ffb1d903a40fb32` で一致し、編集前のWAVとは異なった。[RIFF](../../local/juce-retirement-dec01/appkit-native-motif-all-tabs-proof.tsNsvV/boundary-riff.json) · [WAV](../../local/juce-retirement-dec01/appkit-native-motif-all-tabs-proof.tsNsvV/accepted-boundary-audio.log)

同じ署名済み候補の通常再生で、Play Markerを1,536 tickに置いた `Host` を2回再演奏した。各回とも境界前は無音で、境界を越えてからMotifが48 kHzで6,000フレーム発音した。Stop後のピークとコールバック・締切・経路の欠落は0だった。候補と検証資料をCT2000X8へ保管した。[通常再生の境界前後](../../local/juce-retirement-dec01/appkit-native-motif-all-tabs-proof.tsNsvV/marker-retest.YefkBa/) · [保管台帳](../../local/external-storage/juce-retirement-native-motif-boundary-pane-2026-12-05.tsv)
