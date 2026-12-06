# 独立子文書へのドロップ位置を作業領域の座標で判定

2026-12-05。段階6b。独立方式のドロップ先は、Workspaceが持つ子文書の枠と本文の起点から求める。ポインターを画面座標へ往復させてJUCE peer間で変換していた経路を外した。エディター内の対象検索・ドロップ処理は既存のコンポーネントが扱う。[Workspaceのドロップ座標](../../apps/desktop/src/appearance/Workspace.cpp)

スクロールバー修正と同じ署名済み展開候補 `b978ed16…` で確認した。標準ReleaseはCTest全160件、比較構成は全159件が通過した。[候補と監査](macos-juce-retirement-native-sequence-scrollbar-overlay-2026-12-05.md)

`Layer Study.pro` の作業コピーで、浮動Project Treeから `Chime.wvp` を独立子文書のTimelineへ運んだ。許可されるレーンでドラッグ像を保持し、Escの取消し、配置、Undo／Redoと保存を確認した。保存した `Layer Host.sgp` は先行候補 `9c172b70…` と全バイト一致した。SHA-256は `65fe79ddcf30122c9d4a58749e78aaeff72f89180f4d71589114d5b465b7b6bd`。別プロセスでも同じ保存状態を照合した。[先行の操作](../../local/juce-retirement-dec01/appkit-native-workspace-drop-geometry-proof.5upTHq/wave/wave-reskia-reference/) · [候補の操作と別起動](../../local/juce-retirement-dec01/appkit-native-workspace-drop-geometry-proof.5upTHq/wave/wave-reskia-candidate/)
