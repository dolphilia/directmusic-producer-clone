# 最小化した子文書の帯をAppKitへ直接配置

2026-12-05。段階6b。標準構成は最小化欄全体を主窓のAppKit面へ直接配置する。Reskiaの背景とボタン面、AppKitの復元・閉鎖と横スクロールを1つの帯で管理し、配置用の子コンポーネントを外した。Workspaceが文書の選択、名前と寿命を管理する。[帯の実装](../../apps/desktop/src/appearance/NativeMinimisedStrip.cpp) · [Workspaceへの接続](../../apps/desktop/src/appearance/Workspace.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `d7e9f1b121e9d820f2df806255acbe862185b82f049969e7537785496ed1729f` |
| 署名済みZIP | `c50966401a865f6cd9ed44b08287314280aa6ca227eafbc291bbb167051a69d8` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Windows Focus Baseline.pro` の作業コピーで、Audition、DenseStrips、DockOther、DockTarget、EditPosition、MixedRulers、Velocityを最小化した。英語2×で先行と候補の初期AX座標は左上(504, 878)、1096×17 pt、位置318で一致した。ボタン上からのホイールで248、矢印の長押しで72、つまみのドラッグで右端322へ移った。トラックの左側、AXからの増減と値指定、枠外でリリースしたときの取消し、AXでの復元・閉鎖を確認した。各操作の前後でProject内のファイルは全バイト一致した。[先行のAX](../../local/juce-retirement-dec01/appkit-native-minimised-strip-proof.xhSwpn/before-minimised-en2/overflow-initial.ax) · [英語の操作と診断PNG](../../local/juce-retirement-dec01/appkit-native-minimised-strip-proof.xhSwpn/signed-minimised-en2/)

日本語1×の狭幅では716×17 ptのスクロールバーで同じ操作を確認し、初回描画失敗から復旧した。英語ではテスト用の2×→1×→2×でリサイズ時の失敗を発生させ、前フレームの保持、復旧後の位置248、復元と閉鎖を確認した。同じ署名候補で2文書の切替、横Timelineの再生中のズーム、48 kHzのCore Audio停止を照合した。再生で非ゼロ5,646フレーム、停止後ピーク0、外部コールバック欠落と描画期限超過は各0件だった。[日本語と初回復旧](../../local/juce-retirement-dec01/appkit-native-minimised-strip-proof.xhSwpn/signed-minimised-ja1/) · [倍率変更](../../local/juce-retirement-dec01/appkit-native-minimised-strip-proof.xhSwpn/signed-minimised-resize/) · [作業領域と再生](../../local/juce-retirement-dec01/appkit-native-minimised-strip-proof.xhSwpn/signed-minimised-workspace/)

標準ReleaseのCTest全160件と比較構成全159件が通過した。展開と再リンクの `__TEXT,__text` が一致し、描画専用92オブジェクトのJUCEヘッダー参照は0件だった。標準は `juce_graphics` 18オブジェクト、`juce_gui_basics` 5オブジェクトをリンクする。候補265件と証拠902件をCT2000X8へ保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-minimised-colour-ax-signed.x0vZp9/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-minimised-strip-2026-12-05.tsv)
