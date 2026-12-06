# Add/Remove Container Filesの外枠からTopLevelWindowを撤去

標準macOS Releaseでは、外枠を `Component` とし、タイトルのドラッグ、所有元、初期位置、寸法を `AppKitWindow` へ渡す。独立Container、Script Content、Segment Linksが同じ入口を使う。本文の3一覧と入力、モーダルによる確定と取消しは埋め込みpeerと既存の文書編集処理を使う。比較構成では従来の警告窓を使う。[外枠と入口](../../apps/desktop/src/editors/ObjectGraphEditor.cpp:554)

署名済み展開候補の実行ファイルSHA-256は `f9e4a144d03bac2e013faf5d917525b187790cf468a088fd45ba995ed659ff27`、ZIPは `2e0f1e7eb092af5bc2ae091ade2ad834621cf7392ee4d4686c544ab41365cc40`。標準ReleaseのCTest 160件と比較構成159件が成功した。再リンクの実行コードは展開候補と一致した。`ObjectGraphEditor.cpp.o` の `TopLevelWindow` 参照は比較構成だけにあり、標準でJUCE `DesktopWindow` を直接参照するソース単位は6から5になった。製品リンクには `juce_graphics` 18、`juce_gui_basics` 5オブジェクトがある。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-container-files-component-signed.wcSITX/)

英語2×の `Script Audition Proof.pro` で `Runtime Set.cop` のSort Byを変更し、一覧と親のEsc、Embed／Referenceの追加・削除、Reset、Returnでの確定を確認した。先行 `1c3b807a…` と窓の初期・別起動 `(337,270)` と移動後 `(378,297)` が一致し、各880×414 pt・1,457,280画素が全て一致した。Scene ControllerをReferenceに追加した保存COPのSHA-256は両候補とも `7bab0cfcd04e092961e8d7e42a923ec210dd0ba9bd5df95099c05d8441832aef` だった。Undoでは入力COPと一致し、Redo・別起動で所属を復元した。[先行と照合](../../local/juce-retirement-dec01/appkit-container-files-component-proof.oh1tHlEa/)

Script ContentとSegment LinksからもSort Byと取消しを確認し、作業前後のProject一式が一致した。日本語1×で初回サーフェス失敗、英語で同じEV2785の2×→1×→2×で倍率変更時の失敗から復旧した。英語2×の診断PNGは1,760×828 pxだった。[Script](../../local/juce-retirement-dec01/appkit-container-files-component-proof.oh1tHlEa/signed-container-script-en2/) · [Segment Links](../../local/juce-retirement-dec01/appkit-container-files-component-proof.oh1tHlEa/signed-container-segment-en2/) · [初回復旧](../../local/juce-retirement-dec01/appkit-container-files-component-proof.oh1tHlEa/signed-container-initial-verified-ja1/) · [倍率変更](../../local/juce-retirement-dec01/appkit-container-files-component-proof.oh1tHlEa/signed-container-resize-verified-en2/)

候補264ファイルと検証資料487ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-container-files-window-host-2026-12-04.tsv)
