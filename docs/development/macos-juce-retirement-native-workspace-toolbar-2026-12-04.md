# WorkspaceツールバーのAppKit操作と浮動窓

2026-12-04。段階6b。標準のWorkspaceツールバーではProperties、Cascade、Zoom In／Out、拍・小節の境界停止、Panic、試聴などの補助停止をAppKitのボタンへ移した。Reskiaのボタン、区切りと選択表示をドックと浮動窓で共用し、浮動窓の埋め込みpeerを外した。Treeの分割線などのSVGカーソルを作る処理も、製品のJUCEヘッダーを使わない描画ターゲットへ移した。[ツールバー](../../apps/desktop/src/appearance/NativeWorkspaceToolbar_mac.mm) · [コマンド接続](../../apps/desktop/src/Main.cpp) · [カーソル](../../apps/desktop/src/appearance/NativeIconAssets_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `8f7e83ea02ed3f4915132be46bc0169b57bb0bfca80c72bd3a38abbf1491a17b` |
| 署名済みZIP | `55538c23616afbd5890b2c7ce5f6b1941ccd15cd3ecbf7a49ea63b7082c6c26d` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Vertical Integration.pro` の英語2×と日本語1×で横・縦Timelineを使い、ドックと浮動の拡大・縮小、Propertiesの開閉、タイトルから再ドックを確認した。狭い日本語窓の再試験では、Propertiesと重ならない位置へ浮動窓を移した。英語の7ボタンはドック・浮動・再ドックで先行とAX座標・有効状態が一致し、PropertiesのAX値はAppKitの数値で切り替わった。保存済みの主窓・浮動窓設定を使った別起動で、Workspace窓が `(429, 543)` ptの242×55 ptに現れ、埋め込みpeerの診断値が `false` であることを確認した。英語1×の初回描画失敗からの復旧、独立WaveとDLS Wave Poolのツールバーからの拡大と横スクロールも照合した。各Projectと音楽ファイルのハッシュは前後で一致した。[日英・別起動と初回失敗](../../local/juce-retirement-dec01/appkit-native-workspace-toolbar-accepted-proof/) · [AX座標比較](../../local/juce-retirement-dec01/appkit-native-workspace-toolbar-accepted-proof/workspace-controls-geometry.json)

48 kHzのCore Audioで `00 Integrated Segment.sgp` を演奏し、ドックのBeatと浮動のBarで、先行と同じ1,536 tickと3,072 tickに停止した。浮動のPanicでも自然終了前に止まり、3回ともモニター欠落は0件だった。音響録音・聴取と横・縦の画面反映の再計時は統合受入に引き継ぐ。[演奏と停止](../../local/juce-retirement-dec01/appkit-native-workspace-toolbar-accepted-proof/native-horizontal-en2/)

標準ReleaseのCTest全160件と比較構成の全159件が通過した。展開アプリの署名と再リンクした `__TEXT,__text` を照合し、描画専用83オブジェクトのJUCEヘッダー参照は0件だった。標準のリンク入力には `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。CT2000X8へ保管した候補265件と証拠218件のハッシュ、展開候補の署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-workspace-toolbar-ax-signed.ILZwcE/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-workspace-toolbar-2026-12-04.tsv)
