# Motif LengthとScript Content IdentifierのAppKitシート

浮動PropertiesのMotif LengthとScript DesignerのChange Content Identifierを、親窓に付くAppKitシートへ移した。本文は既存の `TextEntryContent` を共用し、両フォーム専用のJUCE peerとモーダル管理を外した。診断は開いているシートから取得する。[Motif Properties](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Script Content](../../apps/desktop/src/editors/ObjectGraphEditor.cpp)

署名済みarm64展開実行ファイルのSHA-256は `4c3e791aac72119e233a86eff83208e76d825a73b5ef653d9807c6506de5a75f`、ZIPは `9fe6a304dc61fc112311b3a79b15260d2d3a2643817cc21e6564579d60f64015`。標準160件と比較159件のCTestが通過した。パッケージと実行資料を外部保管先で照合し、展開アプリの署名を再検証した。[保管台帳](../../local/external-storage/juce-retirement-document-entry-appkit-sheets-2026-12-03.tsv)

- 英語2×のMotif Lengthで、長さの事前選択と3桁制限を確認し、1小節から2小節へ変更した。保存StyleのSHA-256は先行と同じ `40ae993453583b478bef1f943dd735abce7bd7e35d938cc9bc6b8b5b7799221d`。別起動で「2」の事前選択を確認した。日本語1×の初回生成失敗からの復旧、TabとShift＋Tab、Escでの取消しを確認した。[先行比較](macos-juce-retirement-motif-length-2026-12-01.md) · [実行資料](../../local/juce-retirement-dec01/appkit-document-entry-sheets-proof.nt2op0/motif-length-en2-save/)
- Script Contentでは英語2×と日本語1×で、既存の `Samples` の事前選択、クリックとTab、取消し、`Scene` の重複警告、空白を除いた `Samples_Layout` の確定、Undo／Redo、保存と別起動を確認した。日本語で初回生成失敗からの復旧も確認した。両言語の保存SPPは先行と全バイト一致し、SHA-256は `d9d0b5d7253a1e13eb77266be7761ea6c519c7259743ec32b3066bae63609405`。[先行比較](macos-juce-retirement-content-identifier-2026-12-02.md) · [英語](../../local/juce-retirement-dec01/appkit-document-entry-sheets-proof.nt2op0/identifier-en2-final/) · [日本語](../../local/juce-retirement-dec01/appkit-document-entry-sheets-proof.nt2op0/identifier-ja1-final/)
