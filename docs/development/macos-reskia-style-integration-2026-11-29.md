# 展開候補でのStyle DesignerとPattern／Motifの統合試験

署名済みarm64展開候補の実行ファイルSHA-256は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。同じ候補の通常・Reskia Release各159件のCTestと、描画面の強制失敗からの復帰を引き継いだ。英語1280 pt・2倍のAppKit窓を使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。操作と採取結果は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-style-integration.IEtFB5/`。[同じ候補の構築と復帰試験](macos-reskia-auxiliary-integration-2026-11-29.md#secondaryの枠数入力と12枠の操作)

## Style Settings・既定Band

`Style Designer Study.pro` の入力SHA-256は `7f7735bb09569e1bf9aec6b373c615599fc91c233fd85a81f7b741f5d74dad4b`、`Heartland Study.stp` は `2d1c4368c5be835773bffe3cd9fdb11c01f381c40a8a4c5dbc76a1a68313c685`。両方式の別コピーでPattern Aを選び、コンテキストメニューをEscで閉じた。Style Settingsの仮入力116.125 BPMを取り消すと112.000に戻った。Band一覧からDefaultを選んで既定を指定し、Undo／Redoの各段階を保存した。Redo後にツールバーのTempoを115.50 BPMへ変更し、別起動でTempoと既定Bandを復元した。証拠は `style-{reskia,juce}/{edit,reopened}/`、手順は `run-case.zsh` と `style.zsh`。[Style Designerの先行受入](macos-reskia-style-designer-2026-11-29.md)

## Pattern／Motifフォーム

別の作業コピーでStyle SettingsのTempo欄の全選択、右矢印でのキャレット、Esc、Returnとスピンを比較した。Pattern Aを開き、名前 `A Paint Probe` の選択・取消し・確定、Undo／Redoと保存、別起動を照合した。Motif accordionのPartフォームでは、仮入力 `Motif Paint Probe` を選択し、Escで元の名前に戻した。保存したSTPは両方式で全バイト一致した。独立RIFF読取で、TempoとPattern名の変更がそれぞれ対象チャンクに収まり、他の子文書のバイトを維持することを確認した。

Tempo欄の51,648画素では文字の周辺468画素に差があり、入力・選択範囲と枠は同じ位置だった。復元後のMotif試聴は両方式で48 kHz、サンプルフレーム61,031、ピーク約0.02420、3072 tickを確認した。期限超過、ルーティング・外部コールバックの欠落はいずれも0件だった。証拠は `forms/{direct,legacy}/{edit,reopened}/` と `forms/verified.json`、独立読取は `forms/verify.py`。[フォーム入力の先行試験](macos-reskia-style-input-2026-11-29.md)

## Groove・EmbellishmentとChord Rhythmの表示

別コピーでPattern AのEmbellishmentを仮入力してEscで取り消した。開いた同じフォームで長さを1から2小節、Grooveを1–25から4–22、Embellishmentを0から5に変更した。確定・保存、Undoで入力と全バイト一致、Redoで変更値の再現を照合した。別起動後のフォームは同じ値を表示し、一覧に2小節、範囲4–22、IntroとFillに当たる `IF` が表示された。

独立RIFF読取でPattern A以外のチャンクを保持したことを確認した。Chord Rhythmの `rhtm` は第1小節のビット値5を保持し、第2小節に0が加わった。保存STPは両方式で一致し、SHA-256は `2a68ec8fe06d2c366c36e22cbe1769978cad0fad69ffbb66b85ad36a88fff3ea`。長さ変更後のChord Rhythmセルの比較領域2,464画素は同一だった。GrooveとEmbellishmentは数値・文字の周辺にそれぞれ259画素、86画素の差があり、AXの値と矩形は一致した。通常ログでセルと範囲・フラグのAppKitへの出力を確認した。証拠は `rhythm/{direct,legacy}/{edit,reopened}/`、`rhythm/verified.json`、`pixels/*.json`。操作は `rhythm/run.zsh`、独立読取は `rhythm/verify.py`。

## BandがないStyleと900 ptの窓

メイン窓を900 pt・2倍にして `Bandless Study.stp` を開いた。Style BandsとDefault Style Bandは無効で、Bandsラベルの右クリックにはNew Bandが表示された。Escで閉じると無効状態を維持した。窓の幅、両部品の矩形とメニューの位置、Projectと素材の全ハッシュが一致した。通常ログでStyleの一覧・範囲・Chord Rhythmと右クリックメニューのAppKitへの出力を確認した。証拠は `bandless-900/style-{reskia,juce}/edit/`。

## Motifの終了とS4の範囲WAV

既定BandとTempoを保存した試行の別起動でMotif accordionを再生した。自然終了の後も残響を処理する間はPrimaryのフラグが残ったため、フラグ解除まで採取した。両方式で自然終了、残響後のピーク0と、実機コールバックの期限超過・欠落0件を確認した。既定BandとTempoを変更して保存したSTPは両方式で全バイト一致し、SHA-256は `2755ad84a3f9450639274bff3f88391338a31aea26a8a41328316cf9304c792b`。証拠は `style-{reskia,juce}/reopened/playback-settled.json` と `verified.json`。

別素材のS4で外部Style Trackと組み込みPatternの0〜6144 tickを両方式で書き出した。4本はそれぞれ先行基準と全バイト一致し、入力ハッシュを維持した。外部Style TrackのWAVのSHA-256は `21a94216256a156275d5ced48c3c4959327af71bff68b49523d2967b264cacdc`、組み込みPatternは `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。再試験は `verify-s4.zsh`、証拠は `s4-{external,embedded}-{reskia,juce}/`。[比較素材と先行の範囲WAV](macos-reskia-style-input-2026-11-29.md#再生と描画面の復帰)

## 浮動Chordmap Properties

`Chord Edit.pro` の別コピーで `C to G.cdp` を開き、F11で浮動Chordmap Propertiesを表示した。入力ProjectのSHA-256は `f94d2166c643ed20a73061e45411a0372fcd43c69f76d3ec25b98ab9d6087d8f`。名前欄の選択と右矢印によるキャレット表示からEscで元の値に戻した。開き直して `Return Map` をReturnで確定し、別の名前 `Focus Map` をTabで確定した。Tab後の移動先はFixedだった。2つの編集のUndo／Redoと保存、別起動の名前とFixedを両方式で比較した。

選択とキャレットのAX値・矩形は一致した。選択中の入力欄8,024画素では、文字の周辺1,370画素に差があった。保存CDPは両方式で全バイト一致し、`Focus Map` のSHA-256は `1d2877b79dbc8e2883531d82414b38959f629d75d8d848a6d79e9de6bba032d6`。独立RIFF読取でCDPの名前とProject中の対応する参照情報の変化を確認し、他の子文書を保持した。浮動窓と名前欄のReskiaからAppKitへの通常出力を確認した。証拠は `chordmap-next/{direct,legacy}/{baseline,edit,reopened}/`、操作は `chordmap-next/run.zsh`、独立読取は `chordmap-next/verify.py`。[名前欄の先行受入](macos-reskia-chordmap-input-2026-11-29.md)

## 候補別の通常描画

先行試験と合わせた58実行で描画名151種類を確認した。この範囲の通常時に観測した暗黙のJUCE描画・合成は0件だった。個々のログと描画先は `covered-routes.json` と `coverage.py`。アプリのソースに変更は加えていない。
