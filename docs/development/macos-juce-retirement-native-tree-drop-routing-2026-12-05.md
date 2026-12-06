# Project Treeのドロップ先をAppKitの作業領域から決める

2026-12-05、段階6b。行ドラッグの対象窓をAppKitから確認し、Treeの表示範囲か、作業領域で手前にある文書を選ぶ。文書の内部では既存の編集入力へ渡し、Wave配置の有効時刻・Layer・Variationの判定を使う。標準のドラッグ経路からJUCE Desktopのウィンドウ一覧走査を外した。[Project Treeのドラッグ](../../apps/desktop/src/appearance/ReskiaDragImage.cpp) · [作業領域の重ね順](../../apps/desktop/src/appearance/Workspace.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `384d09aecae7441a7e7c6be8044a96f2ad7e4d3255cabd7b42b5f79ea220fb7e` |
| 署名済みZIP | `154821786d905a01d5522a1dbe5f8207f0d3ecc68b07b55b823a6b8268471fa6` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `a15e30fe9c35e821fdff617182407feb4813bf6260815f1ec2b497d7a5c3acd8` |

共有・独立方式の両方で、`Layer Study.pro` のTreeから `Chime.wvp` を空のSegmentへドラッグした。範囲外のドロップと有効な位置でのEsc後に保存結果は変わらず、有効位置ではガイドを表示し、挿入・Undo・Redo・別起動を確認した。両方式の保存SGPは先行と全バイト一致し、SHA-256は `276fd13be5917a026b0862cbee00019e77296d3c35ec06fc3504737218a660de`。英語2×のTreeでフォルダーの移動・Option複製と取消し、日本語1×で行ドラッグの初回描画失敗からの復旧とEscを照合した。[ドラッグ・Treeと保存](../../local/juce-retirement-dec01/appkit-native-tree-drop-routing-proof.VXHkXv/) · [保存ハッシュ](../../local/juce-retirement-dec01/appkit-native-tree-drop-routing-proof.VXHkXv/wave-placement.sha256)

独立方式のスクロール試験でMute矢印が一度2段進んだ。マウスの押下と離上の送信を一つの試験補助にまとめ、送信間隔49.035〜56.516 msの計16操作を採取した。候補と先行の各2試行で、Sequenceは57→58→57、Muteは0→1→0、Sequenceのつまみは57→87.495。共有方式でも矢印とつまみを確認した。[矢印とつまみの画素](../../local/juce-retirement-dec01/appkit-native-tree-drop-routing-proof.VXHkXv/rail-paired-click-pixels.txt)

標準ReleaseのCTest全160件と比較構成の全159件が通過した。リンク監査では製品側73オブジェクトの描画・文字・画像などの対象シンボルへの直接参照と、描画ライブラリ140オブジェクトのJUCEヘッダー依存が0件。編集用コンポーネントに `juce_graphics` 18、`juce_gui_basics` 5オブジェクトが残る。候補267ファイル、操作記録731ファイルのSHA-256と展開アプリの署名を照合してCT2000X8へ保管した。[候補と監査](../../local/juce-retirement-dec01/appkit-native-tree-drop-routing-signed.DYftuh/) · [アーカイブ台帳](../../local/external-storage/juce-retirement-native-tree-drop-routing-2026-12-05.tsv)
