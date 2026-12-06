# Set Pattern LengthのAppKitモーダル

内蔵Pattern TrackのPatternタブから開くSet Pattern LengthのJUCE peerを外した。AppKitがMeasuresの入力、スピン、ボタンとモーダルを扱い、Reskiaが本文と操作部を描く。入力が有効なときだけ小節数を確定し、浮動PropertiesのLengthボタンへ入力を戻す。既存のPattern編集とUndo／Redoを使う。[AppKit窓](../../apps/desktop/src/editors/PatternLengthDialog_mac.mm) · [Propertiesの入口](../../apps/desktop/src/editors/ProducerProperties.cpp) · [先行の親フォーム](macos-juce-retirement-pattern-length-parent-2026-12-02.md)

arm64展開候補の実行ファイルは `82b24a520f8cc5d72b72e1626fb7810596e7a21d8f4869f2ad292c1bb6975ff5`、ZIPは `c638d156886dd582cc80a87f67acc5b2a81ad466070776153c2f880fbd8ab2d3`。標準ReleaseのCTest 160件と比較構成159件が通過した。[署名候補とCTest](../../local/juce-retirement-dec01/appkit-pattern-length-modal-signed.Iyru2D/)

- `Project2.pro` の `Segment1.sgp` から、英語2×と日本語1×で初期16、スピンと上キーによる17、0の無効、1と999の端点、Tab、Esc、Cancelと親への復帰を照合した。英語2×の初回描画失敗と2×→1×→2×の復旧、通常の診断PNGも確認した。英語2×の初期枠は先行と同じ270×96 ptで、本文540×136画素のうち1,259画素に最大5階調の差があった。[英語](../../local/juce-retirement-dec01/appkit-pattern-length-modal-proof.POHN4O9d/full-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-pattern-length-modal-proof.POHN4O9d/full-ja1/) · [初回復旧](../../local/juce-retirement-dec01/appkit-pattern-length-modal-proof.POHN4O9d/initial-en2/) · [倍率往復](../../local/juce-retirement-dec01/appkit-pattern-length-modal-proof.POHN4O9d/resize-en2/) · [診断](../../local/juce-retirement-dec01/appkit-pattern-length-modal-proof.POHN4O9d/diagnostic-en2/)
- 17小節を確定し、Undoを無変更保存と比較して一致した。Redo、保存と別起動も照合し、日英と先行候補のSGPは全バイト一致した。独立したRIFF検査で16→17小節とリズム末尾4バイトの追加を確認した。0〜6,144 tickの範囲WAVは4本とも48 kHz・ステレオ・203,689フレームで先行と全バイト一致した。Core Audioで48 kHzの再演奏と2回のStop後のピーク0を確認した。[RIFF・範囲WAV・Core Audio](../../local/juce-retirement-dec01/appkit-pattern-length-modal-proof.POHN4O9d/audio/summary.json)

再リンクの実行コードは展開候補と一致した。描画専用48オブジェクトのJUCEヘッダー参照は0件で、JUCE Graphicsのシンボル行は837件。標準の静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[リンク監査](../../local/juce-retirement-dec01/appkit-pattern-length-modal-proof.POHN4O9d/linkage/summary.json)

署名候補253ファイルと検証資料503ファイルをCT2000X8へ保管し、SHA-256を照合した。検証資料には統合受入に向けた音響の予備試験も含めた。[保管台帳](../../local/external-storage/juce-retirement-pattern-length-modal-2026-12-04.tsv)
