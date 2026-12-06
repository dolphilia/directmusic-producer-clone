# 標準ツールバーのAppKit操作と浮動窓

2026-12-05。段階6b。標準ツールバーのファイル操作、Project Tree、文書整列、縦表示、再生表示方式の選択、SettingsをAppKitへ移した。ドックと浮動窓でReskiaの本文を共用し、浮動窓の埋め込みpeerを外した。Workspaceツールバーと、ボタンの描画・クリップ内のAX位置を共用する。[標準ツールバー](../../apps/desktop/src/appearance/NativeStandardToolbar_mac.mm) · [ボタン描画](../../apps/desktop/src/appearance/NativeIconAssets_mac.mm) · [製品の接続](../../apps/desktop/src/Main.cpp)

| 対象 | SHA-256 |
| --- | --- |
| ZIPから展開したarm64実行ファイル | `8519e5ca6f68df2953bae40e4807fd0ee1b19e1fda85cf8310a8b840a14408ca` |
| 署名済みZIP | `65b68e24be64b6b037b72c85841025daf1fbd84dc2268e4099de1f058e4cb3db` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

`Vertical Integration.pro` を英語2×と日本語1×で開き、ドックと浮動窓からTreeの表示切替、縦表示、再生表示方式の候補とEsc、Page Turnの確定と再ドックを照合した。英語でCreate New File(s)、Open Producer document、Insert Files into Project、Save Segment As、Settingsを開いてEscで戻った。浮動窓でもCreate New File(s)とSettingsの取消しを確認した。移行前後のドック状態で全11操作部のAX座標と有効状態が一致した。比較候補のOpenパネルでは自動取消しが完了しなかったため、その比較結果は座標とパネル表示までとした。操作後の音楽ファイルとProjectは試験前のハッシュに一致した。[日英の操作と各パネル](../../local/juce-retirement-dec01/appkit-native-standard-toolbar-accepted-proof/) · [ドック状態の座標比較](../../local/juce-retirement-dec01/appkit-native-standard-toolbar-accepted-proof/docked-geometry.json)

英語の別起動では `(429, 543)` ptの浮動位置と埋め込みpeerなしを確認した。英語1×で本文の初回描画失敗を発生させ、以降の操作と再ドックを確認した。同じ候補で `00 Integrated Segment` と `01 Integrated Child` を開き、横整列、縦整列、WorkspaceツールバーのCascadeで2文書の枠がそれぞれ異なる位置へ移動した。Workspaceツールバーの横Timelineズーム、Properties、48 kHz再生中のBeat、Bar、Panicも再試験した。[浮動位置](../../local/juce-retirement-dec01/appkit-native-standard-toolbar-accepted-proof/cold-standard-en2/) · [2文書の整列](../../local/juce-retirement-dec01/appkit-native-standard-toolbar-accepted-proof/arranged-native-retest-en2/controls-by-arrangement.json) · [Workspaceの回帰](../../local/juce-retirement-dec01/appkit-native-standard-toolbar-accepted-proof/workspace-regression-en2/)

標準ReleaseのCTest全160件と比較構成の全159件が通過した。展開アプリの署名と再リンクした `__TEXT,__text` を照合した。描画専用84オブジェクトのJUCEヘッダー参照は0件。標準のリンク入力には `juce_graphics` 18オブジェクトと `juce_gui_basics` 5オブジェクトが残る。候補265件と証拠218件をCT2000X8に保管し、ハッシュと展開アプリの署名を照合した。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-native-standard-toolbar-fixed-signed.OSk2cD/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-standard-toolbar-2026-12-05.tsv)
