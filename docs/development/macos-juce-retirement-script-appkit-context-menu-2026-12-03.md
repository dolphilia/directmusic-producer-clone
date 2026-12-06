# ScriptメニューのAppKit所有

Scriptの変数とルーチンのメニューはAppKitの入力とアクセシビリティで開く。変数は非活性パネル、ルーチンは親に収まる場合にウィンドウ内の専用Viewとして出す。標準の両入口から `juce::PopupMenu` の生成を外し、実行中の値の編集とルーチン起動は既存のコマンドへ渡す。[Scriptの実装](../../apps/desktop/src/editors/ScriptEditor.cpp) · [AppKitウィンドウと項目](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

署名済みarm64展開実行ファイルのSHA-256は `f60e295138cae94016f592cbc88e4229638217af9bc21b4fb66bb32dd7d207fe`。ZIPは `7d7b2a00997dbccc7961133b34a3cc044b27f4eab65345cb29ca709e5afe19b4`。標準160件と比較構成159件のCTest、保管先の署名、パッケージ253件と実行資料117件を照合した。[保管台帳](../../local/external-storage/juce-retirement-script-appkit-context-menu-2026-12-03.tsv)

`Script Audition Proof.pro` の `Scene Controller.spp` でCount 7を選択した。英語2×でクリック、日本語1×で下キー・ReturnからSet Variableを開き、Esc後に7を保持した。変数の独立パネルとルーチンの親内ViewをAXで確認した。英語で変数メニューの診断PNG、日本語で各メニューの初回失敗からの復旧を照合した。[英語](../../local/juce-retirement-dec01/appkit-script-context-owner-proof.CnwHC4/script-en2-verified/) · [日本語](../../local/juce-retirement-dec01/appkit-script-context-owner-proof.CnwHC4/script-ja1-verified/)

StartSceneをルーチンの右クリックメニューから実行し、両言語でCount 12に更新した。48 kHzのCore AudioでDLSを英語49,152フレーム、日本語42,496フレームまで採取し、両方のピークは0.0104220463。ルーティング・外部callback欠落とレンダー期限超過は各0。Project一式の操作前後のハッシュは一致した。
