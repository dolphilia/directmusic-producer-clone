# Pattern、Style、ChordMap、Waveの文書メニュー

2026-12-03（日本時間）。独立Pattern／MotifのPiano Roll、内蔵Patternの専用Variation Choices、Style DesignerのPatterns／Motifs一覧、ChordMapのChord Path／Signpost、Wave Toolsのメニューを共用のReskia描画に接続した。親文書の前面に項目、選択・無効・チェック、区切り、ショートカットを表示する。メニューの表示位置、マウス・キー、AX、コマンドは既存の入力ホストが扱う。横Timelineの親子メニューも同じ実装を使い、開いている最前面のメニューを診断PNGに出力する。[共用メニュー描画](../../apps/desktop/src/appearance/NativePopupMenuLook.h) · [署名済み候補のハッシュ](../../local/juce-retirement-dec01/document-context-menus-signed.fA3jTq/sha256)

先行候補はarm64 `3ff7f89d734265d1f75282c17e57908829ac82c0a03edd4f25c7867aa166c1b3`。ZIPから独立して展開した候補は `864c6e5b61e2d21501e4bf058d087dae06d33a6c7811b2c3c11666e524449b7b`、ZIPは `38742fdc997714aeef4dda5b555837ccaa7ccfb0f92135975704aa94614f9f1b`。署名を照合し、標準160件・互換159件のCTestが通過した。[標準CTest](../../local/juce-retirement-dec01/document-context-menus-signed.fA3jTq/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/document-context-menus-signed.fA3jTq/compat-ctest.log)

| 文書と操作 | 結果 |
| --- | --- |
| `Heartland Study.stp` のStyle Designer | accordionのメニューをEscで閉じ、Pattern AをDuplicateで複製した。Undo／Redoと別起動でA Copyを確認し、先行と保存STPが全バイト一致した。日本語1×／2×と英語1×の初回サーフェス障害後を照合した。[英語の編集](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-style-full-en2/) · [別起動](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-style-reopened-en2/) · [初回失敗のログ](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-style-fault-en1/runtime.log) |
| `Path Study.pro` の `EditMap.cdp` | Chord Pathで2DMのEnd Signpostを切り替え、Signpost表で行のCopy／Pasteを実行した。無効なCut／Pasteと有効化後のPasteを照合し、各操作のUndo／Redoと保存CDPが先行と全バイト一致した。[英語の編集](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-chord-full-en2/) · [日本語2×](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-chord-ja2/) |
| `Stereo.wvp` の波形の右クリック | Select AllでSet Loop From Selectionが有効になった。Clear Sample Loopの保存前のUndo／Redoを照合し、保存WVPは先行と全バイト一致した。別起動でClear Sample Loopの無効を確認し、Wave ToolsのAuditionとStopを実行した。48 kHzのコールバックでWave出力を観測し、止めた後のピークと欠落は0だった。[英語の編集](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-wave-history-en2/) · [別起動のCore Audio](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-wave-audition-en2/wave-audio.json) |

英語2×のMotif一覧メニュー25,600画素とWaveメニュー369,340画素は、診断PNGと同じ矩形の実画面でRGBの最大差がそれぞれ1だった。[画素照合](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/diagnostic-pixels.txt)

独立PatternのInsert NoteとUndo／Redo、MotifのSelect AllとEsc、専用Variation Choicesの行コピー・IMA切替とUndo／Redoを同候補で照合した。Patternの保存STPとIMAの保存SGPは先行・試作と全バイト一致した。共用の横TimelineではMarkerのMark AllとScriptのPasteの親子メニュー、選択・履歴・保存を再試験した。[Patternの編集](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-independent-pattern-en2/) · [Variation Choicesの編集](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/final-independent-variation-en2/) · [保存ハッシュ](../../local/juce-retirement-dec01/document-context-menu-proof.w86luF/saved-sha256.txt)

署名済み候補257ファイルと検証資料912ファイルをCT2000X8へ保管し、転送元とハッシュを照合した。[保管台帳](../../local/external-storage/juce-retirement-document-context-menus-2026-12-03.tsv)
