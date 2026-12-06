# Timelineの開閉・VariationとSettingsの表示ラベル

標準の開閉ボタンの面をReskiaで描き、Timelineの旧開閉描画と選択一覧の旧枠を比較構成に移した。Variationボタンは標準で `Button` を使い、既存の選択、フォーカス、文脈メニュー、ダブルクリックを引き継ぐ。Settingsの表示ラベルは共用の読取り専用部品を使い、従来のReskia面で描く。[開閉とVariation](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Settings](../../apps/desktop/src/appearance/ApplicationSettings.cpp)

標準160件と比較159件のCTestが通過した。arm64署名済み実行ファイルは `80ab41e6fc2a7d8341508175749749b4b04af7863593b9938258b3f9d79bb3d6`、ZIPは `37e91a53e2de906c4d765fbba04fefc9a6190bbe192c34710bea5d2d43d679aa`。標準の製品オブジェクトで旧 `ProducerDisclosureButton::paintFace` の参照・定義は0件、`Label` を生成する翻訳単位は12から11へ減った。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補と監査](../../local/juce-retirement-dec01/appkit-timeline-variation-settings-signed.mHTiSj/)

- Settingsは英語2×のGeneral、Experimental Features、無効表示、Keyboard Shortcuts、Audio / MIDIで対象ラベルを比較した。5領域122,440画素とAXは先行 `8e2c2ba6…` に一致した。ウィンドウの移動、Workspace Toolbarの切替と別起動を確認した。初回障害ではAppKitの状態を記録し、診断PNGとEscでの復帰を確認した。
- Sequence Partは英語1280 pt・2×と日本語900 pt・1×で、使用済みPChannelの拒否、連続追加、Undo／Redoと別起動を確認した。日本語の試行では初回障害からの復旧を確認した。保存SGPのSHA-256は先行と同じ `7c1dc70e0ad45e2fce89e461fbef6bb9c2053a7ca236c5e2126d5cc089bfa820`。
- `Embedded.sgp` のPattern TrackとPartを展開し、Variationの単独切替、ダブルクリックでVariation 2だけを表示、無効化・再有効化、Undo／Redoを照合した。選んだ描画領域は英語2×の8状態で各41,480画素とAXが一致した。ソロの保存SGPは先行と同じ `644a17ed49dbd5ffb6298c007a12d36b3d90c78dae3d22472a2cfe802e9b595e`。別試行で48 kHzのCore Audioコールバックに非ゼロ20,480フレームを確認し、音声処理の期限超過、外部コールバック欠落、ルーティング欠落はいずれも0件だった。

比較画像、AX、保存値とログは試験資料にある。候補266ファイルと試験資料449ファイルをCT2000X8へ保管し、全ファイルのハッシュと展開後の署名を確認した。[試験資料](../../local/juce-retirement-dec01/appkit-timeline-variation-settings-proof.HNAhjO/) · [保管台帳](../../local/external-storage/juce-retirement-timeline-variation-settings-2026-12-04.tsv)
