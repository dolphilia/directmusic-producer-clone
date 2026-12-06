# 編集ウィンドウの寸法制約と画面範囲を切り離す

2026-12-05、段階6b。標準の子文書は共有・独立方式の編集枠を同じ寸法関数で制約する。共有方式は作業領域を基準にし、独立方式のリサイズはAppKitの配置基準から画面作業領域へ変換する。音符配色のコンパクト表示の配置にもAppKitの作業領域を使う。[子文書の寸法と画面範囲](../../apps/desktop/src/appearance/Workspace.cpp) · [音符配色](../../apps/desktop/src/editors/ProducerProperties.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `d2f74a00372fe44c3682c16755fc77061b25bf79f62fb9669636848779b91e93` |
| 署名済みZIP | `442de36fb1ac8678b7216860920d3419d550e7ce77ea76f4618bd86017bc81a7` |

実装から取り出した同じ寸法関数を、固定seedで生成した65,536件についてJUCEの旧制約と照合した。移動と全方向のリサイズの組合せ、窓と表示範囲の境界値、負座標を含む全件で結果が一致した。[寸法比較](../../local/juce-retirement-dec01/appkit-native-document-bounds-check.oVzDwx/result.txt)

実画面では英語2×の共有・独立の両方式で2文書の移動とリサイズ、重ね順、最小化・復元と48 kHz再生中のズームを照合した。両方式の停止後ピーク、外部callback欠落、期限超過は各0。日本語1×で主窓のリサイズ、最小化と全画面、別起動の寸法復元を確認した。標準ReleaseのCTest全160件と比較版の全159件が通過した。[主窓と子文書の記録](../../local/juce-retirement-dec01/appkit-native-editor-screen-geometry-proof.l4rZEt/) · [候補とCTest](../../local/juce-retirement-dec01/appkit-native-editor-screen-geometry-signed.93xKCI/)

日英の音符配色で同一画面の2×と1×、RGB入力、取消し、カスタム色、Undo／Redoを確認した。英語で別起動時に `247B5A` が復元された。日英の保存SGPは先行と全バイト一致し、SHA-256は `2747f26e279e504e90d49ccd8ddc6874eced9f2920cf97f4c88f275b6a90a016`。試験用のキー入力ではABCに切り替え、終了後に元の日本語入力へ戻した。[日英の配色・履歴・別起動](../../local/juce-retirement-dec01/appkit-native-editor-screen-geometry-proof.l4rZEt/note-colour-verified/)

候補と操作・寸法比較の記録をCT2000X8へ保管し、ファイルのSHA-256と展開アプリの署名を照合した。再リンク監査では製品側73オブジェクトに描画・文字・画像の対象シンボルへの直接参照が0件、描画ライブラリ140オブジェクトにJUCEヘッダー依存が0件だった。`juce_graphics` 18、`juce_gui_basics` 5オブジェクトと `ProducerLook.cpp` の旧メニュー型参照が残った。[リンク監査](../../local/juce-retirement-dec01/appkit-native-editor-screen-geometry-signed.93xKCI/linkage/) · [アーカイブ台帳](../../local/external-storage/juce-retirement-native-editor-screen-geometry-2026-12-05.tsv)
