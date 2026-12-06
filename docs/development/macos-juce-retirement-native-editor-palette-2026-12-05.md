# 標準版の旧メニュースタイル参照を外す

2026-12-05、段階6b。標準版の `ProducerLook` からJUCEの `LookAndFeel_V2` 継承を外した。編集中の残存JUCEコンポーネントには既存の配色を設定し、Waveの日本語ラベルでは同じ設定を識別して文字寸法を維持する。製品固有の旧メニュースタイルと既定スタイルの上書きは比較構成で使う。[配色と比較用の描画](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Wave項目のラベル](../../apps/desktop/src/editors/WavePropertyControls.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `0932fe5f338c1a50ff13d62ac8605c6c3d1ecae7da53560a42c1ac1a3b4163f4` |
| 署名済みZIP | `50c6062630e117f43508d85c2495dbb82ba557fbcbe192481ed44ef0dacf94b9` |
| 監査用再リンクと署名済み実行ファイルの `__TEXT,__text` | `86d7102d7e8a68c5f3e0f7d4bd19b57257f26152335b5573027f8ed81e0f5733` |

英語2×と日本語1×で主窓メニューのマウス切替、Command＋E、Escと子文書ボタンを確認した。日本語は初回失敗からメニューが復旧する条件も試した。Wave項目のタブ、時刻の取消しと適用を両言語で確認した。英語2×の共有・独立方式ではSequenceの上下ボタンが57→58→57、つまみが57→87.495、Muteが0→1→0となり、各操作後の矢印とつまみの画面を保存した。標準ReleaseのCTest全160件と比較版の全159件が通過した。[日英の画面と入力](../../local/juce-retirement-dec01/appkit-native-editor-palette-proof.A714Dr/) · [候補とCTest](../../local/juce-retirement-dec01/appkit-native-editor-palette-signed.gc1Ypd/)

製品側73オブジェクトで旧メニュー型と監査対象のJUCE描画・文字・画像への直接参照は0件だった。描画ライブラリ140オブジェクトのJUCEヘッダー依存は0件。編集中のコンポーネントと入力のため、アプリへのリンクには `juce_graphics` 18、`juce_gui_basics` 5オブジェクトが残る。候補267ファイルと操作記録306ファイルをCT2000X8へ保管し、SHA-256と展開アプリの署名を照合した。[リンク監査](../../local/juce-retirement-dec01/appkit-native-editor-palette-signed.gc1Ypd/linkage/) · [アーカイブ台帳](../../local/external-storage/juce-retirement-native-editor-palette-2026-12-05.tsv)
