# 浮動Properties共用窓の埋め込みホストを撤去

2026-12-05。段階4・6b。macOS標準構成の浮動Properties共用窓から、JUCEの埋め込みコンポーネントとpeerを生成する分岐を外した。編集した値や案内は専用または共用のAppKit本文へ渡す。対象を表示できないときは既存のAppKit空表示を使う。閉鎖、切替後のフォーカス、窓位置は同じ共用窓が管理する。[浮動窓の実装](../../apps/desktop/src/Main.cpp) · [共用本文の先行受入](macos-juce-retirement-native-chordmap-reference-fallback-2026-12-05.md)

再展開した署名済みarm64実行ファイルは `340baa3d378070f2313e1ed1aede57e5234c9926aed2a81a7119c1f399ff7c71`、ZIPは `ff1fd0f3c26e8e4303b836b18f1e7cf406b3c0c317cfb525cccc74437955b358`。標準160件と比較159件のCTestが通過した。再リンクの `__TEXT,__text` は候補と一致し、描画専用140オブジェクトのJUCEヘッダー参照は0件。監査で数えた `Component` シンボル行は前候補の2,586から2,584に減った。標準リンクは `juce_graphics` 18入力、`juce_gui_basics` 5入力を引き継ぐ。[候補とCTest](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-signed.XWXMxQ/) · [リンク監査](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-signed.XWXMxQ/linkage/linkage/summary.json)

- 文書がない状態で英語2×と日本語1×のF11、空表示、Command＋Wと再表示を照合した。日本語では初回の描画障害と復旧も確認した。[英語](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-proof.ewN6pk/all-native-empty-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-proof.ewN6pk/all-native-empty-ja1/)
- Wave配置の4タブ、Start Tickの取消しと25への確定、Undoから空表示への切替、Redoと先行一致のSGPを確認した。ParameterではCurve(s)、Object、Track Group Assignment、Flagsを往復し、数値のEsc、縦横のFlipと保存バイトの保持を確認した。DLSとStyleの案内は日英で本文と診断PNGを照合した。[Wave](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-proof.ewN6pk/all-native-wave-item-en2/) · [Parameter](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-proof.ewN6pk/all-native-tabs-en2/) · [DLS](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-proof.ewN6pk/all-native-dls-en2/) · [Style](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-proof.ewN6pk/all-native-style-ja1/)
- Muteの経路変更、保存・履歴と別起動は先行と同じSGPになった。別起動の48 kHz再生でDLS 33,792フレームを観測し、停止後のピーク0、経路・コールバック・締切の欠落0件を確認した。[MuteとCore Audio](../../local/juce-retirement-dec01/appkit-properties-window-peer-free-proof.ewN6pk/all-native-mute-en2/)

候補と7ケースの証拠をCT2000X8へ保管した。[保管台帳](../../local/external-storage/juce-retirement-properties-window-peer-free-2026-12-05.tsv)
