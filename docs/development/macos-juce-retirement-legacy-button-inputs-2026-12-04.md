# 標準ReleaseでTextButtonとToggleButtonの直接生成を終了

横Timelineの選択・見出し・Wave Layer、ピアノロールのズーム、ChordMapの節点、WaveとStyleの操作ボタン、共用Propertiesのチェックとラジオを共用入力型へ移した。既存のReskia面が状態を表示する。チェックのAXは現在値と操作を公開し、ラジオの役割を保持した。標準の製品オブジェクトで `TextButton` と `ToggleButton` の直接生成がともに0件になった。[共用入力](../../apps/desktop/src/appearance/EditorControlButton.h) · [チェックのAX](../../apps/desktop/src/appearance/ProducerLook.cpp)

署名済みarm64候補のSHA-256は `dcd1f7995d23fea62283b77924b34654134ff1a3d4eb17eeddf7fd64756fd672`、ZIPは `6e2bb979550325fcf152d3b50ace927b8f5f1e54442f7f42a3cb309156202f88`。標準Release160件と比較構成159件のCTestが通過した。描画専用64オブジェクトのJUCEヘッダー参照は0件。標準リンクは `juce_graphics` 18入力と `juce_gui_basics` 5入力で、`Viewport` の直接生成は16翻訳単位だった。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-legacy-button-inputs-signed.SMwTUd/)

英語2×でWave画面、横TimelineのPattern、ChordMapのPathとSignpost、Style、DLSを照合した。PatternのVariationと切替の保存SGP、ChordMapの2つのCDP、StyleのSTPとDLSループ360フレームのDLPは各先行と一致した。DLSは48 kHzで鍵盤試聴と停止を確認した。日本語1×のInversion Constraintsは初回描画失敗から復旧し、F2・G♯2・C♯3、Legalの1→0、履歴と別起動を照合した。[操作、保存と証拠](../../local/juce-retirement-dec01/appkit-legacy-button-inputs-proof.kl4hkP/)

候補265ファイルと検証資料437ファイルをCT2000X8へ保管した。全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-legacy-button-inputs-2026-12-04.tsv)
