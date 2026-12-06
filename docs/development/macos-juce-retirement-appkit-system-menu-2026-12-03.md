# macOSメニューバーのAppKit接続

標準構成でメニューバーとアプリケーションメニューを `NSMenu` から作る。項目名、使用可否、チェック、ショートカット、アクションは既存のコマンドと共用モデルから取得する。項目の状態は開く際にも取得し、メニューを追跡している間の全体更新は閉じた後に行う。Services・Hide・QuitとファイルパネルはAppKitの操作に接続する。アプリ内のメニューバーは既受入のReskia面を使う。[AppKitメニュー](../../apps/desktop/src/appearance/AppKitMainMenu_mac.mm) · [コマンドとの接続](../../apps/desktop/src/Main.cpp)

署名済みの先行は `045e40273fc687f0c5301c2ff20368eedd73810d540e6e005aa9a16533d626a2`。新しい展開候補は `eb4a171978633f34deb12b705f2b69bf70be44c0f76d734329f251a02ecde1d4`、ZIPは `19087e2ea815c6f88edbd7c6ee3e51a7e4ffd307c5e50767b1b68955050b5f19`。標準160件と比較159件のCTestが通過した。候補257ファイルと証拠79ファイルを外部保管先と照合した。[候補](../../local/juce-retirement-dec01/appkit-system-menu-signed.FgSZe1/) · [保管台帳](../../local/external-storage/juce-retirement-appkit-system-menu-2026-12-03.tsv)

英語2×の `Meter Study.pro` でFile 19件、Edit 33件、View 33件、アプリメニュー8件の項目名、順序、有効、ショートカット、チェックを先行と照合した。試作の起動直後にはJUCEの初期化がメニューを置き換え、製品のグループが表示されなかった。標準で製品が作ったメニューを維持するよう修正し、上記の全項目が一致した。[AXの比較](../../local/juce-retirement-dec01/appkit-system-menu-accepted.eb4a1719.NsHgAeYW/menu-comparison.json)

英語2×と日本語1×の展開候補で、FileのImportとEditの無効なUndo、ViewからTransportとWave Variationを開き、32項目から7を選択した。Settingsを開いてEscで閉じ、参照ProjectのOSパネルを開いて取り消した。英語ではCommand＋コンマからもSettingsを開いた。編集後にアプリメニューのQuitを選択し、保存確認をEscで閉じて編集に戻った。再度Command＋Qを送り、試験用コピーの変更をNoで破棄して終了コード0を確認した。日本語1×の確認後は2×へ戻した。[英語2×と終了確認](../../local/juce-retirement-dec01/appkit-system-menu-accepted.eb4a1719.NsHgAeYW/signed-en2/) · [日本語1×](../../local/juce-retirement-dec01/appkit-system-menu-accepted.eb4a1719.NsHgAeYW/signed-ja1-verified/)

この候補ではメニューをAppKitが所有し、起動とアプリケーションの終了要求はJUCEランタイムが受ける。次は標準のエントリー、実行ループ、終了要求をAppKitへ接続する。
