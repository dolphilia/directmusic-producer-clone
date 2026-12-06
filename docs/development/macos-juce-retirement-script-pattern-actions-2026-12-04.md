# Scriptの外部Source取り込みと内蔵Patternの編集確認

ScriptのUse Inline Sourceと内蔵PatternのQuantizeは共用AppKit通知を使う。内蔵PatternのEdit VelocityはAppKitの入力シートで数値とモーダル操作を受け、既存の選択音符と編集履歴へ渡す。[Scriptの取り込み](../../apps/desktop/src/editors/ScriptEditor.cpp) · [内蔵Patternの編集](../../apps/desktop/src/editors/Timeline.cpp)

署名済み展開候補のarm64実行ファイルは `8abd22fff13be7984543f2a553d3ecacb35244a8a7b8d53d7c77732d7edd90fb`、ZIPは `a4d614818c5f0962f87401880c73d1fd67bcbc52fad1dc0de665a34af56ef85e`。標準Releaseの160件、比較構成159件のCTestが通過した。[署名とCTest](../../local/juce-retirement-dec01/appkit-script-pattern-actions-signed.fR1Jon/)

`Script Audition Proof.pro` の外部Sourceで日英の取消し、Copy Source、本文の編集可否、保存、Undoを照合した。日本語1×で警告の初回サーフェス失敗から復旧した。取り込み後のSPPは先行・英語2×・日本語1×で全バイト一致し、SHA-256は `ca9fa9f6c8042408c51016bf37ff3dee65f3fad5974bf51a3d2ad70fd27e4483`。UndoでProject一式が入力に戻った。[英語](../../local/juce-retirement-dec01/appkit-script-pattern-actions-proof.Lrvryx/source-en2/) · [日本語と復旧](../../local/juce-retirement-dec01/appkit-script-pattern-actions-proof.Lrvryx/source-ja1/)

`S4 Integration.pro` の内蔵Patternで選択音符のVelocityを57％に変更し、取消し、Undo／Redo、保存と別起動を確認した。SGPのSHA-256は先行と同じ `0e7b35ee16ddcba87284377b08a71e817d13ea80917002278a2a2056adffacdb`。この素材の選択音符は格子上にあり、Quantizeの取消しと確定のどちらでもSGPが一致した。Edit Velocityでは初回サーフェス失敗から復旧し、先行と同じ350×200 ptの画面をAppKitシートとして表示した。Quantizeは先行と同じ419×150 ptだった。[先行](../../local/juce-retirement-dec01/appkit-script-pattern-actions-proof.Lrvryx/prior-pattern-final-en2/) · [入力・履歴と復旧](../../local/juce-retirement-dec01/appkit-script-pattern-actions-proof.Lrvryx/pattern-verified-en2/)

候補253件と検証資料314件をCT2000X8へ保管し、全件のハッシュと展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-script-pattern-actions-2026-12-04.tsv)
