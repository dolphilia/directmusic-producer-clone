# 独立子文書の縦TimelineをAppKit外枠に配置

2026-12-05、段階6b。独立方式の縦Timelineを、横Timelineと同じAppKit子文書ホストへ直接置いた。縦Timelineの選択座標、描画更新、フォーカスと文書データは各エディターが保持する。[Timelineの表示経路](../../apps/desktop/src/appearance/NativeEditorCanvas.h) · [独立子文書](../../apps/desktop/src/appearance/Workspace.cpp)

ZIP展開候補 `9c172b7076112cd0a4de6692fdfa8cfadcfec04baf3f281adefc1d8e6f7a4e4c` で、英語2×の共有・独立方式のウィンドウ重ね順、縦ルーラーのメニューとAX、日本語1×の初回描画障害からの復旧を照合した。後続候補 `b978ed16…` で48 kHz再生と停止も確認した。[日英の画面と操作](../../local/juce-retirement-dec01/appkit-native-independent-vertical-surface-proof.k5PGQp/)

Tempoを挿入すると浮動Propertiesにキーウィンドウが移る。比較と候補の両方で、主窓のタイトルをクリックして編集側にキー入力を戻した後、Undo／Redoと保存を照合した。編集後とRedo後のSGPは先行と全バイト一致し、SHA-256は `496d698ce760408bec6b799ad7d6ab8ff884ded0d526d9e59cffb74e23378424`。Undo後も先行と一致し、SHA-256は `53026e01d96981ea223283761fb2f72033f8b8a7c2fe2b176eee131f768ec015`。[候補の操作と保存](../../local/juce-retirement-dec01/appkit-native-independent-vertical-surface-proof.k5PGQp/latest-history-editor-retry/) · [先行の保存](../../local/juce-retirement-dec01/appkit-native-independent-vertical-surface-proof.k5PGQp/reference-history-editor-retry/)

候補267件と検証資料309件のSHA-256と、展開済みバンドルの署名を保管先で照合した。[保管台帳](../../local/external-storage/juce-retirement-native-independent-vertical-surface-2026-12-05.tsv)
