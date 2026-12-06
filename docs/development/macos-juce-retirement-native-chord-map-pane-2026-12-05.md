# Chordmap PropertiesのAppKit本文

2026-12-05。段階4・6b。浮動するChordmap Propertiesの名前と固定・可変モードをAppKit窓に直接載せ、標準Releaseからこの本文の埋め込みJUCE peerを外した。名前とモードの更新は既存のChordMap文書、履歴と変更通知を使う。Connection Propertiesへの切替も同じ窓で処理する。[フォーム](../../apps/desktop/src/editors/NativeChordMapProperties_mac.mm) · [文書の更新](../../apps/desktop/src/editors/ProducerProperties.cpp) · [先行のConnection Properties](macos-juce-retirement-native-chord-connection-2026-12-05.md)

署名ZIPは `ff9574b95b336a3da2cfc6a86788a9068f314f4472fc3ae5c6b569157531f4cb`。新規展開したarm64実行ファイルは `3a4ce3aa193ddcda98a0f71e18f2ce3798840a136e07b8dbc9c19c9fca1f31ab`。標準ReleaseのCTest全160件、比較構成全159件を確認した。再リンクの `__TEXT,__text` は展開済み候補と一致した。描画専用107オブジェクトのJUCEヘッダー参照は0件。標準には `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補・CTest・リンク監査](../../local/juce-retirement-dec01/appkit-native-chord-map-pane-signed.7lj6QY/)

`StylePlayer Proof.pro` の `C to G.cdp` を英語1280 pt・2×と日本語900 pt・1×で開いた。名前のEsc、確定、固定と可変の切替、接続の無効欄の連動、Undo／Redoと別起動を確認した。英語では日本語IMEで変換中の入力を取り消して元の名前へ戻し、再入力した「日本語」を確定した。最終名「接続の和声」はTabで確定し、Fixedへフォーカスが移った。左右キーでもモードを切り替えた。英語2×のラジオのAX矩形は先行と一致し、名前欄は先行の120×19 ptから118×17 pt、タブ幅は68 ptから67 ptになった。日英とも今回の本文の表示では `propertiesHasEmbeddedPeer` が `false` だった。[英語・IME・キー操作](../../local/juce-retirement-dec01/appkit-native-chord-map-proof.maahpX/kana-confirm-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-chord-map-proof.maahpX/signed-ja1/)

英語で診断PNG 782×344 pxと2×→1×→2×を照合し、倍率変更失敗時に先行するReskiaフレームを保持した。日本語で初回作成失敗を注入し、復旧後に編集と別起動を確認した。名前、可変モードと接続1→2の重み・長さを変更した日英のCDPは先行に全バイト一致した。SHA-256は `4cdce2a141402034397a0dfe41cdc6798373649b25e91c13ddd515d05a78a7a0`。独立RIFF検査で他の値が保持されることを確認した。[診断と復旧](../../local/juce-retirement-dec01/appkit-native-chord-map-proof.maahpX/kana-confirm-en2/diagnostic.png) · [独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-chord-map-proof.maahpX/map-riff.log)

同じ候補で `Path Study.pro` の接続切替から `PathProbe.sgp` を生成した。保存CDPとSGPは先行と全バイト一致した。別プロセスで48 kHzのCore Audioを再演奏し、288,000 DLSフレームで自然終了、終了時ピークと経路・コールバック・期限超過の欠落は各0件だった。[生成と再演奏](../../local/juce-retirement-dec01/appkit-native-chord-map-proof.maahpX/generation-signed/) · [外部保管台帳](../../local/external-storage/juce-retirement-native-chord-map-pane-2026-12-05.tsv)
