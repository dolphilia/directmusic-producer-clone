# Pattern Partの親窓と選択子窓のAppKit化

標準ReleaseのAdd New Part DisplayをAppKitのモーダル窓に載せた。PChannelの数値・スピン・読み取り専用名、状態、ボタンとフォーカス移動をAppKitで扱う。Link To Existing PartとSelect PartRef to displayは親窓に接続する。Timelineは選択結果を受け取り、Partの作成・リンク・表示と履歴を管理する。親子3窓の旧JUCE部品は比較用の構成で使う。[親窓の実装](../../apps/desktop/src/editors/PatternPartDisplayWindow_mac.mm) · [選択子窓](../../apps/desktop/src/editors/PatternPartChoiceWindow_mac.mm) · [Timelineへの接続](../../apps/desktop/src/editors/Timeline.cpp)

arm64署名済み実行ファイルのSHA-256は `9198fe92ee19f6eed1834c0483964a6c64878b5e7c94158c144b0f5dd1c93876`。警告修正後のビルドも同一実行ファイルになった。保管したZIPは `57a5676905500cf3496a8256ebf6c07628b41d7fc0da1a39dcff99111a526b6e`。標準160件と比較159件のCTestが通過した。描画専用61オブジェクトのJUCEヘッダー参照は0件だった。未stripの `Component` 関連シンボル行数は3,070から2,957。リンク入力には `juce_graphics` 18件、`juce_gui_basics` 5件が残る。[候補と監査](../../local/juce-retirement-dec01/appkit-pattern-part-display-window-signed.RCIMIT/)

英語1280 pt・2×と日本語900 pt・1×で `S4 Integration.pro` の `Embedded.sgp` を開いた。PChannel欄のTab、スピンの上限4,294,967,292、名前欄の読み取り専用、リンクと表示のEsc、Return、子窓を閉じた後の親フォーカスを照合した。日本語では行のダブルクリックで確定した。リンクと表示を確定した保存結果、Undo／Redo、別起動は先行 `721ed6e8…` と一致し、保存SGPのSHA-256は `b64d8995ad6873ea7876dcdc7edc0fcdd070c66e900ac3f0dd7234d69e064954`。PChannel 10を新規作成し、Undoの前後とRedo・別起動を確認した。作成後のSHA-256は `ba0870a9f9cbc35adf1ef34ad0a099bf1de602786aea92d4e97a39a6d4a24f7a`。[操作と保存値](../../local/juce-retirement-dec01/appkit-pattern-part-display-window-proof.usukfw/)

英語2×の親窓は先行と同じ312×163 ptだった。4状態の本文各168,480画素のうち2,008〜2,942画素に差があり、チャンネル最大差は4〜12だった。ボタンと数値欄のAX矩形は一致し、ラベルのAX矩形は各辺が1 pt広かった。Linkの94,468画素とDisplayの4状態各71,200画素の一覧は先行と一致した。親窓の初回サーフェス障害を注入し、状態表示、開き直し後の編集と624×270 pxの診断PNGを採取した。[画素比較](../../local/juce-retirement-dec01/appkit-pattern-part-display-window-proof.usukfw/client-and-list-pixel-comparison.txt) · [初回復旧と診断](../../local/juce-retirement-dec01/appkit-pattern-part-display-window-proof.usukfw/candidate-initial-en2/)

編集したSGPを両候補で別起動し、0〜6,144 tickの48 kHzステレオPCMを書き出した。192,000フレームのWAVは全バイト一致し、SHA-256は `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。Core Audioでは両候補とも48 kHz、DLS発音384,000フレーム、非ゼロ出力1,590,287フレームを記録した。自然終了後のピーク、外部callback欠落、期限超過、配送欠落は0だった。[範囲WAVとCore Audio](../../local/juce-retirement-dec01/appkit-pattern-part-display-window-audio.wIPqjd/pattern-part-display-audio/report.json)

署名候補265ファイル、試験資料456ファイル、音声追試38ファイルをCT2000X8へ保管し、ハッシュと展開後の署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-pattern-part-display-window-2026-12-04.tsv)
