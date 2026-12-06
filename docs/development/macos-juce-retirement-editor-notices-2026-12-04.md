# 編集画面の共通警告と内蔵Patternの削除確認

DLS試聴先の検証、Variation Choicesの行数不一致、ChordMapの重複接続、SignpostとDLSのエラーを共用のAppKit通知へつないだ。内蔵PatternのPart・Track削除確認も同じ窓を使う。以前の `NativeMessageBoxBody` とJUCE peerによる共用警告窓を製品ソースから撤去した。[通知の入口](../../apps/desktop/src/appearance/ProducerLook.cpp) · [内蔵Patternの確認](../../apps/desktop/src/editors/Timeline.cpp)

署名済み展開候補のarm64実行ファイルは `669d0f2e907ab1c219f0428bbb474f6f3952c95877bdc5ffe536fda77b3161cf`、ZIPは `314d48ca17e4537d2388d5667cd700fbd02f36807a36ad7e00802f48031e38af`。標準Releaseの160件、比較構成159件のCTestが通過した。描画専用55オブジェクトのJUCEヘッダー参照は0件。製品の `ComponentPeer` 直接参照のあるコンパイル単位は2から1へ減った。JUCEのデスクトップ窓型は `ProducerLook.cpp` に残り、静的リンクは `juce_graphics` 18入力、`juce_gui_basics` 5入力だった。[署名とCTest](../../local/juce-retirement-dec01/appkit-editor-notice-signed.ZcC7f2/) · [リンク監査](../../local/juce-retirement-dec01/appkit-editor-notice-signed.ZcC7f2/linkage/linkage/summary.json)

`S3 Study.pro` の試聴先に1 Hzを入れて警告を表示した。英語2×で倍率変更時、日本語1×で初回のサーフェス失敗から復旧した。診断PNGは1180×332 pxと590×166 px。警告をReturnで閉じ、44100 Hzへ訂正して通常終了した。別起動で試聴先を復元し、Project一式のハッシュを保持した。英語の窓は先行の `(12,65)` の462×166 ptから、主窓を基準とする `(390,350)` の590×166 ptへ変わった。[先行](../../local/juce-retirement-dec01/appkit-editor-notice-proof.ceGPWU/prior-dls-verified-en2/) · [英語](../../local/juce-retirement-dec01/appkit-editor-notice-proof.ceGPWU/dls-verified-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-editor-notice-proof.ceGPWU/dls-verified-ja1/)

`Path Study.pro` のChordMapで既存と同じ接続先へドラッグし、警告をReturnで閉じて保存してもCDPとProjectが入力と一致した。`S4 Integration.pro` のVariation Choicesでは1行をコピーして2行へ貼り付け、警告をEscで閉じて無変更のSGPを確認した。[ChordMapの接続](../../local/juce-retirement-dec01/appkit-editor-notice-proof.ceGPWU/chord-en2/) · [Variation行の貼り付け](../../local/juce-retirement-dec01/appkit-editor-notice-proof.ceGPWU/variation-verified-en2/)

`S4 Integration.pro` の内蔵PatternでDisplayの削除をEscで取り消してから確定し、Undo／Redoと別起動を照合した。キャンセルとUndoのSGPは入力と、Redoと別起動は保存物と全バイト一致した。保存SGPのSHA-256は `4d71345a30d2d493912a37a89b0f410dbd61ab8dd29f569367d6427e31585d52`。[Patternの削除確認と履歴](../../local/juce-retirement-dec01/appkit-editor-notice-proof.ceGPWU/pattern-verified-en2/)

候補264件と検証資料304件をCT2000X8へ保管し、全件のハッシュと展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-editor-notices-2026-12-04.tsv)
