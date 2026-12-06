# 共用Propertiesのラベルを表示専用コンポーネントへ移す

標準の共用PropertiesとContainer参照からJUCEラベルを外した。表示文、余白、文字高と、読み取り専用のAX値をアプリ側で保持する。Note、Curve、Chord、Pattern Partなどの親画面が、従来のReskiaの描画関数でラベルを配置する。Echo曲線の見出しにも同じコンポーネントを使う。[共用ラベル](../../apps/desktop/src/appearance/NativePropertyControls.h) · [アクセシビリティ](../../apps/desktop/src/appearance/ReadoutAccessibility.h)

署名済みarm64展開候補 `f2043005a6833863d0073f563ccbb76e6a8cfdf1ec260f1fd347a6769d179001`。ZIPは `505f9f43caf67a6eba04a65c559d1c72dd590348ea1ff93a8e913d8d71e1905f`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-property-labels-signed.d83YRw/) · [外付け保管台帳](../../local/external-storage/juce-retirement-native-property-labels-2026-12-04.tsv)

英語2×のNoteでAXが先行と一致し、820×820画素の比較では4,560画素に差があり、最大差は5階調だった。英語のNoteとPattern Part、日本語のCurveの保存SGPは各比較元と全バイト一致した。英語のEchoの値とフォーカス、日本語1×のChordMap接続の数値・モード、Container参照のAliasも、履歴・保存・別起動まで確認した。[保存と画素の比較](../../local/juce-retirement-dec01/appkit-native-property-labels-proof.SQLj6o/comparison.txt) · [各入口の操作](../../local/juce-retirement-dec01/appkit-native-property-labels-proof.SQLj6o/)
