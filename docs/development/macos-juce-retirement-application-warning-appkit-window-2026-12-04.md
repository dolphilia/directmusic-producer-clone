# DLS DesignerとSignpost TrackのAppKit警告窓

空のDLS Instrumentを選んだときと、Compose Chordsの参照が欠落または不一致のときに、AppKitの独立ウインドウを開く。既存のReskia描画で本文、警告記号、OKを描き、AppKitがマウス、キー、AXを扱う。警告を閉じたら元のTreeまたはCompose Chordsへフォーカスを戻す。[警告窓](../../apps/desktop/src/appearance/ApplicationWarningWindow_mac.mm) · [既存の描画面](macos-juce-retirement-warnings-2026-11-30.md)

展開実行ファイルのSHA-256は `4a2ae7910ee15f6906b467a45b63003413447d84163b6a10fd1f04d39fef0967`、ZIPは `87c311990b593ed109595c22ef3c200ad7e6b216d823bfd6b4c70444d08741b9`。arm64のバンドル署名を新規展開後に照合し、標準ReleaseのCTest 160件と比較構成159件が通過した。[署名済み候補とCTest](../../local/juce-retirement-dec01/appkit-application-warning-signed.aQ2UGn/)

- 英語2×でDLS Designer、参照欠落のSignpost、参照不一致のSignpostを通常の入口から確認した。マウス、Return、Escで閉じ、呼び出し元のTreeまたはCompose Chordsへの復帰と、素材の全バイト一致を確認した。[DLS](../../local/juce-retirement-dec01/appkit-application-warning-proof.cB4OrHzW/dls-en2/) · [欠落](../../local/juce-retirement-dec01/appkit-application-warning-proof.cB4OrHzW/signpost-en2/) · [不一致](../../local/juce-retirement-dec01/appkit-application-warning-proof.cB4OrHzW/mismatch-en2/)
- 日本語1×で初回の描画作成失敗からDLS警告が復旧し、Signpostの警告と日本語のCompose Chordsへのフォーカスを再試験した。英語のSignpostを開いたまま同一画面で2×→1×→2×と切り替え、リサイズ時の作成失敗後に直前のReskia面を保持し、再描画とReturnを確認した。[日本語DLS](../../local/juce-retirement-dec01/appkit-application-warning-proof.cB4OrHzW/dls-ja1/) · [日本語Signpost](../../local/juce-retirement-dec01/appkit-application-warning-proof.cB4OrHzW/signpost-ja1/) · [倍率往復](../../local/juce-retirement-dec01/appkit-application-warning-proof.cB4OrHzW/signpost-resize-en2/)

再リンクの `__TEXT,__text` は展開実行ファイルと一致した。描画専用39オブジェクトのJUCEヘッダーは0件。JUCE Graphicsのシンボル行は887→885で、残るリンク入力は `juce_graphics` 18と `juce_gui_basics` 5。FileOutputのスクロール付き警告とほかの汎用アラートは別入口として追跡する。[リンク監査](../../local/juce-retirement-dec01/appkit-application-warning-proof.cB4OrHzW/linkage/summary.json)

CT2000X8へ候補253件と証拠160件を転送し、全ファイルの照合と保管側バンドルの署名確認を行った。[保管台帳](../../local/external-storage/juce-retirement-application-warning-window-2026-12-04.tsv)
