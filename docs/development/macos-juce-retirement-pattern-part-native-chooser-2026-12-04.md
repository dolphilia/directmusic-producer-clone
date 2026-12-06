# Pattern Partの選択子窓

Link To Existing PartとSelect PartRef to displayを、JUCEの埋め込みpeerなしでAppKitに直接表示する。行、スクロール、ボタン、AX、診断PNGには既存のネイティブ部品を使う。親のAdd New Part Displayが結果を受け取り、既存のPartリンク・表示とフォーカス復帰を実行する。親の入力仲介とpeerは継続して追跡する。[選択子窓](../../apps/desktop/src/editors/PatternPartChoiceWindow_mac.mm) · [親への接続](../../apps/desktop/src/editors/Timeline.cpp)

arm64署名済み実行ファイルは `edf56d406c40b4feae05a837367a54d9ac7818fd6f0548cf626688755ce989e4`、ZIPは `d800064af631856a7a2ea672d3a8cb7fb530e311720b1ceeca6d7c3e83f63eca`。標準160件、比較159件のCTestが通過した。描画専用の60オブジェクトにJUCEヘッダー参照は0件だった。標準リンクは `juce_graphics` 18入力、`juce_gui_basics` 5入力。[候補と監査](../../local/juce-retirement-dec01/appkit-pattern-part-native-chooser-signed.F7GzMy/)

`Embedded.sgp` を使い、英語1280 pt・2×で両窓の位置と寸法、ボタンと可視行のAXを照合した。Linkの画素94,468とDisplayの4状態各71,200画素は先行 `eae5ab9b…` と一致した。説明ラベルのAX矩形は上下左右1 pt広がり、19件の一覧では画面外の行をAXに出さず、途中まで見えている行を表示範囲に合わせた。長い一覧の行領域は4状態で各87,912画素が一致し、バー領域3,996画素のうち688～692画素に差があった。[英語と長い一覧の資料](../../local/juce-retirement-dec01/appkit-pattern-part-native-chooser-proof.tws4Li/)

LinkとDisplayの初期フォーカスはそれぞれ一覧とOKだった。Tabと下キー、Esc後の親ボタン、Returnで確定後のPChannel数値欄を確認した。日本語900 pt・1×では行のダブルクリックで確定した。Undo／Redoと別起動を確認し、保存SGPのSHA-256は全試行で先行と同じ `b64d8995ad6873ea7876dcdc7edc0fcdd070c66e900ac3f0dd7234d69e064954`。強制した初回障害ではAppKitの状態表示を記録し、復旧後に選択窓の656×284 pxの診断PNGを採取した。[初回復旧と診断](../../local/juce-retirement-dec01/appkit-pattern-part-native-chooser-proof.tws4Li/candidate-initial-en2/)

19件の一覧は両候補でスクロールバーの下矢印、つまみ、ホイール、Home／Endに反応し、Escで親に復帰した。署名候補265ファイルと試験資料638ファイルをCT2000X8へ保管し、ハッシュと展開後の署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-pattern-part-native-chooser-2026-12-04.tsv)
