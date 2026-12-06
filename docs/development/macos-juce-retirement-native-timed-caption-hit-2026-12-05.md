# 横Timelineのイベント名の文字計測をReskiaへ移行

2026-12-05。段階3・6b。横Timelineのイベント名のクリック範囲とドラッグ中の表示幅に、同じReskiaの文字計測を使う。マーカーは拍の格子で幅を決める。選択・移動・履歴は既存の編集モデルを使用する。標準のアプリから比較版のLabelとTextButtonのフォント上書きも外した。[イベント名の表示と操作](../../apps/desktop/src/editors/Timeline.cpp) · [比較版のフォント指定](../../apps/desktop/src/appearance/ProducerLook.cpp)

署名ZIPは `d3c5b2d04ff2c777510efd629e42836e24fa2cec02a33f7765fcf9c8374492e9`。新規展開したarm64実行ファイルは `85f6cc051dcae92b83c1722fb8c9790ca649191804c50cd54473e15d95621d7e`。標準160件と比較159件のCTestが通過した。再リンクの実行コードは展開候補と一致し、描画専用140オブジェクトのJUCEヘッダー参照は0件。製品の静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。標準の `Timeline.cpp` のオブジェクトから `juce::GlyphArrangement` の直接参照と `ProducerLook.cpp` の `FontOptions` 直接参照が外れた。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timed-caption-hit-signed.Pt4v5E/)

英語2×の独立方式で `Event Track Study.pro` のGroove名を選び、ドラッグ中のレイアウト、Escと解放による無変更保存、移動の保存、Undo／Redoを確認した。独立RIFF検査でイベント時刻は3,072→6,144 tick、Groove 3・Spread 2・Repeat 2を保持した。比較した先行 `4b30ea1e…` と保存SGPは全バイト一致した。移動後のSHA-256は `d80281175a71ca673d82d8ef193ee08bf228cd82e7ddf49f75c688fb4e512b29`。[先行](../../local/juce-retirement-dec01/appkit-native-timed-caption-hit-proof.a5ShnG/groove-reference/) · [候補](../../local/juce-retirement-dec01/appkit-native-timed-caption-hit-proof.a5ShnG/groove-candidate/) · [保管台帳](../../local/external-storage/juce-retirement-native-timed-caption-hit-2026-12-05.tsv)
