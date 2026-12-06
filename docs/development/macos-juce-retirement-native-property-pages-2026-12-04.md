# File Details・Container・Triggerのページとタブ

File Details、浮動Containerの参照とSegment Triggerの専用Propertiesで、標準構成の `juce::TabbedComponent` と `juce::TabbedButtonBar` を外した。Reskiaの共用タブ、親が指定するページ矩形、ページ切替時のフォーカスを共通化した。ContainerとTriggerのモデルレス窓は、この共用ページの型で選択を保持する。[タブとページ](../../apps/desktop/src/appearance/NativePropertyTabStrip.cpp) · [モデルレス窓の接続](../../apps/desktop/src/Main.cpp)

署名済みarm64展開候補は `656a71793e84635624dc8153f7956412065554a7b367897b9aaf895a80b6b7a3`、ZIPは `b7b9114efa926233586cc2b5b26b467189cdfed0a1a2a73b7424b68f993f0a0e`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-property-pages-signed.vOuYtS/) · [外付け保管台帳](../../local/external-storage/juce-retirement-native-property-pages-2026-12-04.tsv)

File Detailsの英語2×でDesignとRuntimeを往復し、選択中の長いパスをコピーした。5状態のAXと1,266,720画素が先行と一致した。日本語1×でタブ面の初回作成失敗から復旧し、両ページのパスをコピーした。入力素材は両言語で一致した。[画素とAX](../../local/juce-retirement-dec01/appkit-native-property-pages-proof.RBRJ74/file-comparison.txt) · [日英の操作](../../local/juce-retirement-dec01/appkit-native-property-pages-proof.RBRJ74/file/)

浮動ContainerのDesign、Runtime、Cacheを巡り、埋め込み項目のAliasの読み取り、Keep設定のUndo／Redo、別起動を確認した。保存COPは先行と全バイト一致し、SHA-256は `e11345acede0d0dc3b3f350100c466bd13ede1f7faf62c491c90bbaef7c3a611`。モデルレスのSegment TriggerでBoundaryを開き、BarlineとUse Target AudioPathを設定した。取消し、Undo／Redo、保存、別起動を照合した。保存SGPは先行と全バイト一致し、SHA-256は `65795a02ab788b955706b86767e826d0dd99d564b978260c8b15f765357620b4`。[Container](../../local/juce-retirement-dec01/appkit-native-property-pages-proof.RBRJ74/candidate-container-verified-en2/) · [Segment Trigger](../../local/juce-retirement-dec01/appkit-native-property-pages-proof.RBRJ74/candidate-trigger-verified-en2/)
