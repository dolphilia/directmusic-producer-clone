# Segment PropertiesのInfo入力

2026-11-30。SegmentのInfoでSubject・Author・CopyrightをAppKitの単行入力に接続した。フィールドの値と編集履歴は既存の文書コマンドを通す。Subjectはフォーカス移動で確定する。AuthorとCopyrightはReturnで確定する。Infoのタブをマウスで選んだ際の最初のフォーカス、単行欄からVersionへのTabとShift＋Tabは既存の順番を使う。試作の起動設定は `PRODUCER_NATIVE_INFO_TEXT=1`。部分表示の欄、複数行のInformation、Version、ラベルとタブ枠は共通部品の退役対象に残る。[Infoの入力接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

単行欄から別の窓に移った後も、元のフィールドエディターが文書Undoを受け取る状態を確認した。フィールドエディターのキーダウン処理をその時点のキーウィンドウに限り、文書に戻った後のUndo／Redoを従来の操作で確認した。[キーイベントの対象窓](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm)

## 候補と比較条件

展開先行候補は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作は `c7095af935751fea28819f51a62fd66ab46b2d969bfdc488ba31bae76a503178`、ad hoc署名arm64 ZIPは `7b148938bb8c12d6f5b855e9e98010e027d1a4f9e16da7893a0d18714341e02b`。空の場所に展開し、署名とarm64、標準Releaseの全160 CTestを確認した。固定Reskiaは `b7e15639ead362c657bc63224b20539c536ae0b5`、同梱ライブラリは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。

`Identity Proof.pro`（`441ba13044dee9407384981a103498f93a79d5b589102c393a197cc8bc057795`）と `Target.sgp`（`8dc8fc4901ad11ee2dbe7e26375e24f3315652b1d33d17c3616797122604f277`）を別々に複製した。英語1280 ptの設定は `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a`、日本語900 ptは `2bbb65eb0791a16225ce52971d6db0381974108c84b46e86f5f83fe59186f2ed`。物理2×で、AppKit窓・Reskia部品・エディター・外枠・経路ログを両候補で有効にした。機器列挙が応答しないCore Audioを待たない設定は既存のLoop試験と揃えた。[素材の来歴](macos-juce-retirement-guid-file-details-2026-11-30.md) · [比較時の起動設定](macos-juce-retirement-segment-loop-2026-11-30.md#候補と設定)

## 通常操作と保存

1. Treeで `Target.sgp` の下の `Target` 文書を開いて前面にし、F11で浮動PropertiesのInfoへ入った。Subjectに試し入力してEscで空欄へ戻した。英語は `Metadata Review`、日本語はKotoeriで変換前のひらがな `にほんご` を入力して確定した。TabでAuthorへ移り、Subjectが確定することを照合した。入力ソースは実行前に戻した。
2. Authorに `Author Example`、Copyrightに `Copyright 2026` を入れ、Returnで確定した。Copyright→Version 1→CopyrightのTabとShift＋Tab、文書へ移った後のUndo／Redoを照合した。既存のInformationとVersionも確認した。
3. Targetを前面にした状態でSave Fileを押した。保存SGPは英語の場合 `773b9480e40703c784e6c5f4df971f770ec4d6126b18d9f624aa204f827111c8`、日本語は `5b0b7f1416305e8c71e6fec93c7bd1040ee29f20c33fdf03f3ea2366ffe97c9c`。各言語で先行と試作が全バイト一致し、別起動で同じ値を復元した。独立したRIFF検査でUTF-16LEの3項目、他項目、他のチャンクとProject内の他ファイルを照合した。

AXは `AXTextArea` から `AXTextField` へ変わった。英語のSubject欄は `(972,221,300,24)` から `(971,220,302,26)` ptで、ラベル位置と同じ押下位置を保持した。周囲を含む134,302画素中のRGB差は英語6,198画素、日本語5,062画素。欄内の字形幅は英語Subjectが163→168 px、Authorが157→159 px、Copyrightが157→158 px、日本語Subjectが91→80 px。クリック・フォーカスと文字輪郭を別々に記録した。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `segment-info-window-shortcuts/` と `segment-info-tests/{reference,candidate}-{en,ja}/{edit,reopened}/`。操作は `run.zsh` と `edit.zsh`、部位別画素差は `pixels-en.json` と `pixels-ja.json`、保存データの独立検査は `riff-analysis.json`。Infoの残る状態は1×、見切れ、情報欄の複数行、Versionの編集、GUIDダイアログ、ToolGraphとContainerへの展開。

ウィンドウをまたぐキー操作の変更後、同じ候補でHelpの英語検索と日本語IME、Tree改名のEsc・確定・別起動、Lyricの日本語入力・保存・別起動を再試験した。証拠は `help-query-tests/info-shortcuts-{en,ja}-direct/`、`tree-rename-tests/info-window-shortcuts-direct/` と `lyric-native-tests/info-window-shortcuts/`。

## 見切れと等倍表示

候補 `0f18f91d1bfa704a5f330a7bd90e87549af919dcec332f3de9c8163e61fb84d3`、arm64 ZIP `c7a667e3578f9a42a2c6db56264c76f4a257c1ba4af22d1234f8da6ba6229fd2` で、Infoの単行欄を親ビューの可視領域でクリップした。英語1280 pt・1×で入力、履歴、保存・別起動を再試験した。先行と試作のSGPは2×と同じ `773b9480e40703c784e6c5f4df971f770ec4d6126b18d9f624aa204f827111c8`。倍率は試験後に同じ物理ディスプレイで2×へ戻した。

2×で浮動窓を325×228 ptへ縮め、未確定のSubject `Draft before scroll` を入力し、部分表示から完全に外れる位置までスクロールした。上へ戻すと未確定の値とフォーカスを保持した。TabでAuthorに移ってSubjectを確定し、保存SGPは先行と試作で `4ca8020bfbf691300a2c0cc6c474a39458c55ab9e6563434552909cd16c6eb81` で一致した。画像とAXは `segment-info-clipped-tests/{reference,candidate}-en-scroll/scroll/`、1×の保存と別起動および倍率復元は `segment-info-clipped-tests/` の `display.log` と各作業コピー。

## 標準Reskia Releaseへの切替

`PRODUCER_NATIVE_INFO_TEXT` を削除し、Segment InfoのSubject・Author・CopyrightでAppKit欄を既定にした。この3欄の旧入力欄は標準Reskia Releaseで表示しない。展開候補 `6ac1ccd48a0da4d898dd469bece37f886c70bd58b9b2de54bdfb8d8d13f266f0`、ad hoc署名arm64 ZIP `7f1a684fcffe92c0f30fea5bb4cffa3335f7da9b9eb5c64872b564ecbefe7185`。全160 CTestと比較構成の全159 CTest、展開候補の署名を確認した。日英2×の編集・Undo／Redo・保存・別起動、および編集中のスクロールを新しい候補で再試験し、先行候補と保存SGPが一致した。

`--snapshot-properties` でInfo全体をAppKitから採取した。820×764 pxのPNGは `4ae0a7ae0d15fc994068cce09abe9bcd2924ee24dfa50a1ac5a03b57ccdf03b1`。既定候補の証拠は `segment-info-standard/` と `segment-info-standard-tests/`。次にInformationの複数行を移し、Version、GUIDと他文書の同じ部品を照合する。

## Informationの複数行入力

SegmentのInformationを既存のAppKit複数行入力に接続した。`NSTextView` と `NSScrollView` が本文、折り返し、選択、キャレットとスクロールを表示する。Propertiesの表示範囲でクリップし、情報欄の旧TextEditorは標準Reskia Releaseで非表示。文書の編集コマンドは引き続き `UNFO/UCMT` を変更する。[Infoの接続](../../apps/desktop/src/editors/ProducerProperties.cpp) · [複数行入力](../../apps/desktop/src/appearance/ScriptSourceInput_mac.mm)

展開候補 `e86b70ab24e3692220ec4cac2542c567d5d32663ae1f8bb3555ecf01d45e7a4a`、ad hoc署名arm64 ZIP `09f3c6d616b64f0c398f01a9e450594bfb2b14e1f4b488fa710f662215cf0535`。空の場所へ展開して署名と全160 CTestを確認した。先行候補・素材・起動設定は単行入力の比較と共通。英語1280 ptと日本語900 pt・2×で、`First line` と `Second line` の間に `Middle line` またはKotoeri IMEで入力した `にほんご` を挿入した。Returnで改行し、Command＋Returnで文書へ確定。文書Undo／Redo、Save File、別起動を照合した。先行ではEscの後も未確定の `Do not save` が欄に残った。既定候補では、欄の案内どおりEscで直前の確定済み2行を復元した。

保存SGPは候補間で全バイト一致し、英語 `8297ff86b6ecc848b300f772c72207bf5b5d0ae7717405157594abd9070be364`、日本語 `849531e613f2b2e8cff85cefc525004a7daf27d9d35fb0fb9f9c33a091fc6989`。独立したRIFF検査で `UNFO/UCMT` だけが変わり、他チャンクとProject内の他ファイルは一致した。英語1280 pt・1×でも、同じ値を保存・別起動で確認し、試験後に物理画面を2×へ戻した。

Version 4→Edit GUID→Information→次のグループへのTabと、Information→Edit GUIDへのShift＋Tabを確認した。2×で画面上の本文3行の行間は両候補とも24 px。英語の字形上端は試作が1 px上、幅は2〜3 px広い。本文領域105,020画素中のRGB差は英語2,758画素、日本語2,609画素。`--snapshot-properties` で取得した820×764 pxのPNGは `5e2d6621cc496a4e06ab8a6ed0199640a33aa6a01f287bd52c48bb21282676d5`。

証拠は同じ外部作業領域の `segment-information-accepted/`、`segment-information-accepted-tests/` と `segment-information-1x/`。共有のScript Sourceは複数行入力を追加した前段候補 `ead8a18e…` で日本語IME、選択、Copy／Paste、Undo／Redo、保存・別起動を再試験した。`script-source-tests/information-regression-direct/` の復元SPPは `bdc1d52366586fce22c783b40565c324671c488c4e5868ebde1240a454bd4c48`。

## Versionの4数値欄

SegmentのVersionをAppKitの単行欄に接続した。既存の0〜65535の整数検証と文書の更新コマンドを使う。妥当なVersionでは `AXTextField`、保存済み `vers` が破損している場合は読み取り専用の `AXStaticText` を提示する。標準Reskia Releaseで旧4欄を非表示にし、ラベルとGUIDボタンは共通部品の移行で追う。[既存の文書コマンドと接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

展開候補 `56cc63e56cf2bb0a3d8da9a1ebfbee383015a32ed1fe7ad22dad3eb54f99e153`、ad hoc署名arm64 ZIP `85b810e52bd852864c9a5bcdc245b2bb7c2445935a102911fa515f0977695433`。空の場所へ展開し、arm64と署名、全160 CTestを確認した。先行候補・素材・設定と音声機器列挙の診断条件は上記と共通。英語1280 pt、日本語900 ptの各2×で、Treeの `Target.sgp` の子文書からF11でInfoを開いた。4欄を `1.42.0.0` から `2.43.7.65535` に変え、各欄でReturnを押した。Version 4、Edit GUID、InformationをTabで進み、Shift＋Tabで戻した。文書に戻ってUndoで末尾が0、Redoで65535になり、Save Fileと別起動で4欄を照合した。

日英の先行・試作4本のSGPは `2423cfeadd123daa356586c7d021bdef0dde45134e206912c9e5b495292da99a` で全バイト一致した。独立したRIFF検査で、8バイトの `vers` が `(0x0001002a, 0x00000000)` から `(0x0002002b, 0x0007ffff)` に変わり、他のチャンクとProject内の他ファイルが一致した。`vers` を4バイトに短縮した作業コピーでは、両候補で破損警告と空の読み取り専用欄を表示し、入力を試みても文書は保持された。

標準候補で `65536` をReturnすると範囲外を知らせる警告が開いた。Returnで閉じるとVersion 4は元の0へ戻り、Save File後も入力SGPのハッシュを保持した。証拠は `segment-version-tests/candidate-en-invalid/check2/`。

先行・試作ともPropertiesは410×410 pt。Version各欄のAX境界は44×24 ptから46×26 ptへ左右上下1 ptずつ広がり、同じ中心でクリックできる。日英とも行の27,480画素中、RGB差は1,425画素。最大値 `65535` の幅は61→62 pxで、試作の数字の左端は約5〜7 px左、上端は3〜4 px上。両候補で5桁を表示できた。`--snapshot-properties` の820×764 pxのPNGは `0156d82f65f2cd3039ba46abfb8881a1e65506c2a36936af0d8f2d165f74c0bd`。

証拠は外部作業領域の `segment-version-native/` と `segment-version-tests/`。操作は `run.zsh`、`edit.zsh`、`malformed.zsh`、`diagnostic.zsh`、画像とAXは各作業コピーの `edit/`、`reopened/`、`check*/`、画素比較は `pixels-{en,ja}.json`、保存の独立照合は `riff-analysis.json`。Versionだけを変更する1×の操作は最終候補で再試験する。
