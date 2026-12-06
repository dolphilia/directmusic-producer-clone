# Style Designerの一覧とSettingsの描画退役

2026-12-02（日本時間）。Style DesignerのPatterns・Motifs、一覧枠、Chord Rhythm、範囲とEmbellishment、文書背景と操作部を直接Reskiaで描き、AppKitで提示する。表示範囲の行だけを描画し、既存の一覧ホストがスクロール、選択、AXとTreeとの連動を扱う。Style SettingsとツールバーのTempoを `PeerTextInput` に接続した。ツールバーのAppKit入力はスピン手前で終わり、スピンのクリック領域と保存操作は既存の座標を使う。[実装](../../apps/desktop/src/editors/StyleEditor.cpp) · [AppKit入力](../../apps/desktop/src/appearance/PeerTextInput.cpp)

## 候補と比較素材

先行候補はarm64 `a62cbda1e75a30ce154c782e121b249f68ca545ae17048ac843b1b03ccf5b9cc`。受入候補は `83fbfff09198a1b16b973464deb736aef10ef83bd6d2a7a6f9e78429edeb21a3`、ZIPは `7b72e0ea842e7b345378496e3047a7e1abdf1327f4e0bdf6d2ef255af0d3cd3c`。外部作業ディスク上の標準160件と互換159件のCTestが通過した。別ディレクトリに展開し、署名、arm64実行ファイルとReskiaのハッシュを照合した。[候補のハッシュ](../../local/juce-retirement-dec01/style-designer-candidate.3E3xJO/sha256) · [標準CTest](../../local/juce-retirement-dec01/style-designer-candidate.3E3xJO/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/style-designer-candidate.3E3xJO/compat-ctest.log)

`Style Designer Study.pro` の試行別コピーから `Heartland Study.stp` と `Bandless Study.stp` をTreeで開いた。HeartlandのPatterns 16件、Motifs 4件、Bandlessの空のBand選択を比較に使った。[基準素材のハッシュ](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/prior-style-en2/input.json) · [試験手順](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/acceptance.py)

## 編集と画面比較

Heartlandの一覧でaccordionとPattern Aを選び、Treeに対応する項目が現れることと一覧の選択を確認した。ツールバーのTempoではEscで仮入力を戻し、Returnで112→118.25 BPMを確定した。Style Settingsでは仮の名前をEscで戻し、TabでStyle NameからTempoへ移動し、Returnで `Heartland Proof` を確定した。文書のUndo／Redoは入力フォーカスを一覧へ戻して行った。Tempoと改名の保存STPはそれぞれ先行候補と全バイト一致した。独立RIFF検査では `styh` のテンポと `UNFO/UNAM` の名前が変わり、他のLeafデータが一致した。[編集画面のAXと画素](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/final-edit-pixels.txt) · [先行候補のTempo保存](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/stable-prior-edit-en2/tempo-saved.stp) · [候補の改名保存](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/final-edit-en2/settings-saved.stp)

ツールバーのスピンで112→113→112 BPMと変化し、増加後にTempo欄へフォーカスが戻った。英語1280 ptと日本語900 ptの1×／2×で、一覧の位置、行の値、選択、Settings、Bandlessの無効状態を比較した。900 ptでSettingsを開き、Patternsの縦スクロールを65 ptまで動かして行とスピン・欄のAXを確認した。AX比較では入力役割を揃え、旧来80 ptのTempo欄のうちスピンに重なる16 ptを除いた。日本語と狭幅で比較した領域のAX項目は一致し、文字と部品の縁には画素差があった。[独立RIFFの照合](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/riff.json) · [スピン](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/final-spin-en2/tempo-increment.ax) · [英語1×](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/en1-pixels.txt) · [日本語1×](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/ja1-pixels.txt) · [日本語2×](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/ja2-pixels.txt) · [スクロール](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/scroll-pixels.txt)

一覧とSettingsの診断PNGは、同じ状態の実画面との比較範囲で最大RGB差1階調だった。Patterns・Motifs・文書面・Settingsで初回作成失敗時に状態を表示し、倍率変更の失敗時に直前のフレームを保持した。2×へ戻した後に一覧を選択し、Settingsの値を確認した。共用フォームの呼び出しを変更したChordMapは、Signpost表とMap Detailsの各ページを再試験した。[一覧の診断](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/diag-rows-pixels.txt) · [Settingsの診断](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/diag-settings-pixels.txt) · [障害と復旧](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/fault-surfaces.txt) · [標準と互換の描画経路](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/binary-routes.txt) · [ChordMapの回帰](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/chordmap-form-regression.log)

## 音声の回帰

別プロセスで保存したHeartlandを開いて新しい名前と118.25 BPMを確認し、accordionを一覧から開いてPlay From Startで試聴した。48 kHzのCore Audio callbackでは両候補でサンプル60,760フレーム、非無音63,729フレーム、ピーク0.02420076を得た。自然停止後のピークは0、ルーティング欠落、外部コールバック欠落とレンダー期限超過は各0だった。先行受入のS4外部Styleと内蔵Patternの0〜6,144 tickの範囲WAVも、それぞれ192,000フレームで先行WAVと全バイト一致した。音響録音・聴取と物理ディスプレイ間の倍率変更は最終統合試験に引き継ぐ。[別起動のMotif試聴](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/motif-audio-summary.json) · [S4範囲WAV](../../local/juce-retirement-dec01/style-designer-retirement-proof.pMqUfp/audio/report.json)

受入証拠541ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-style-designer-2026-12-02.tsv)

## 次の比較基準

文書固有面をPattern／Motifへ進める。`Heartland Study.stp` のPattern Aとaccordionを一覧から開き、ページの親、操作部、入力、ロールとVariationの残る描画を確認する。独立したStyle Designerの一覧コンテキストメニューは共通ポップアップの退役に引き継ぐ。[Pattern／Motifの先行比較](macos-juce-retirement-style-bands-2026-11-30.md#次のpatternmotif文書)

## 2026-12-06のStyle Designerの直接AppKit表示

独立Style Designerの文書から埋め込みpeerを外した。テンポ欄とスピン、設定、Band選択と既定化、一覧、タブ順をAppKit文書枠へ直接接続する。Bandsラベルの右クリックは操作の開始時に記録した判定を解放まで保ち、選択欄、Shift＋F10と同じ文書操作を開く。最初の `6e641138…` で独立文書・共有方式の英語編集、スピン112→113→112、Returnとダブルクリック、日本語1×の狭い画面と初回復旧を確認した。Bandsラベルの右クリックは `03db6009…` で修正した。[最初の候補](../../local/juce-retirement-dec01/appkit-direct-style-designer-proof.PMAU50/) · [比較試験](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/prior-style-bands-en2.driver.log) · [修正候補](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/style-bands-en2/)

`03db6009…` の英語2×で、ラベル・選択欄・Shift＋F10からのメニュー、Esc、Bandlessの無効欄とNew Bandだけのメニュー、Defaultへの切替・履歴・保存と別起動を照合した。既定化のSTPは `10cb15ad31f2825e2732e621f0426200ae9d1e503d07f4028f67c86fe711561f` で、先行のStyle Bandsと一致した。Open BandでAlternateを開いてStyleへ戻り、Delete Bandの保存は先行と一致した。BandlessからBand 1を作成し、Undoと保存で元のファイルの全バイトに戻った。日本語1×では900 ptで一覧・設定面の初回描画から復旧した。英語と日本語の独立Style文書で計測した `activeDocumentHasPeer` は `false`。[Band操作と保存](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/style-bands-en2/) · [メニューの実操作](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/style-band-actions-verified-en2/) · [日本語とpeer検査](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/style-narrow-ja1/)

保存・別起動した `Heartland Proof` の118.25 BPMとaccordionの再演奏を確認した。48 kHzで自然停止までの非ゼロ出力は63,729フレーム、停止後のピークとルーティング・外部コールバック・期限超過の欠落数は0だった。S4の外部Styleと内蔵Patternの範囲WAVは先行と全バイト一致した。[別起動とCore Audio](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/style-reopen-en2/motif-core-audio.json) · [S4範囲WAV](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-proof.TlDS07/audio/report.json)

修正候補の署名済み実行ファイルは `03db60095cae13e544d5de146bc643b7e8842f9a1a99f4860b9327b73a6336c7`、ZIPは `d7b6b92aea953de2b916d48dbcd910ae5969139f09be23484b072b7334c8b7b8`。標準160件・比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照とアプリ74オブジェクトの旧部品直接生成参照は各0件で、リンクには `juce_graphics` 18件、`juce_gui_basics` 5件が残る。最初の候補268ファイルと検証210ファイルはCT2000X8にハッシュと署名の照合後に保管した。[修正候補と監査](../../local/juce-retirement-dec01/appkit-native-pattern-variation-rows-signed.1qF3TZ/) · [最初の候補の保管台帳](../../local/external-storage/juce-retirement-direct-style-designer-initial-2026-12-06.tsv)
