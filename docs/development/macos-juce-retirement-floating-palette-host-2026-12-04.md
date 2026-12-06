# 浮動ツールバーとProject Treeの外枠からTopLevelWindowを撤去

標準macOS Releaseでは、浮動ツールバーとProject Treeの外枠を `Component` とし、窓の表示、リサイズ、親への追従、キーウィンドウの通知を `AppKitWindow` に接続した。ReskiaのキャプションはAppKitでキーウィンドウが変わると再描画する。比較構成は `DocumentWindow` を使う。浮動する本文の提示と入力は埋め込みpeerを引き継ぐ。[浮動パレットの外枠](../../apps/desktop/src/appearance/FloatingStatusWindow.cpp:170) · [AppKit通知](../../apps/desktop/src/appearance/AppKitWindow_mac.mm:66)

署名済み展開候補の実行ファイルSHA-256は `99951aa781cbfc5f5d508ac260611522a02ec1887f5137ef4574bd762681fe89`、ZIPは `1587120d178e4e63f45a1558c538d6eae217bda56aef17c9c1f0e371d7d369a5`。標準ReleaseのCTest 160件と比較構成159件が成功した。再リンクの実行コードは署名済み候補と一致した。`DocumentWindow` コンストラクターは比較の `FloatingStatusWindow.cpp.o` にあり、標準は `Component` を生成する。標準でJUCE `DesktopWindow` を直接参照するソース単位は9から7になった。製品リンクには `juce_graphics` 18、`juce_gui_basics` 5オブジェクトがある。[候補とリンク監査](../../local/juce-retirement-dec01/appkit-floating-component-signed.PAi2Wn/)

英語2×の浮動Secondaryで、初期 `(780,440)` の291×175 pt、リサイズ後369×231 pt、タイトルドラッグとEsc、主窓の移動に追従した `(816,464)`、別起動の291×175 ptが先行 `77fb9dff…` と一致した。キーウィンドウになったキャプションの測定点は両候補ともRGB `(2,3,130)`。主窓にキーが戻ったとき、同じ点は候補で灰色 `(129,129,129)` になり、先行は青を保持していた。アクティブ時の全窓は203,700画素中148画素に差があり、初期と主窓にキーが戻った状態は各18,596画素に差があった。[配置と画素](../../local/juce-retirement-dec01/appkit-floating-component-proof.GEgI5b2m/)

英語2×で浮動Project Treeの枝とファイルをキーで操作し、Transportの浮動ドラッグをEscで取り消してからドックし直した。日本語1×ではStandard Toolbarの閉じるボタンにフォーカスを移してSpaceで閉じ、初回サーフェス失敗からの復旧を確認した。主窓からF1でHelpを開き、Command＋Wで戻る経路を再試験した。[Tree](../../local/juce-retirement-dec01/appkit-floating-component-proof.GEgI5b2m/signed-tree-en2/) · [Transport](../../local/juce-retirement-dec01/appkit-floating-component-proof.GEgI5b2m/signed-transport-en2/) · [Standard](../../local/juce-retirement-dec01/appkit-floating-component-proof.GEgI5b2m/signed-standard-ja1/) · [Help](../../local/juce-retirement-dec01/appkit-floating-component-proof.GEgI5b2m/signed-main-help-en2/)

候補264ファイルと検証資料214ファイルをCT2000X8へ保管し、全ファイルのSHA-256と展開後の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-floating-palette-host-2026-12-04.tsv)
