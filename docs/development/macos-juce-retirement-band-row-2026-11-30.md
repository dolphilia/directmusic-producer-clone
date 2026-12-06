# 横TimelineのBands行を直接描画

2026-11-30。英語1280 pt・Retina 2×。先行展開候補 `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c` と、試作の展開実行ファイル `1377c12bba62cf3b8847f42c0724531b435e1eab7c07651fea672ad80d1ab83d` を比較した。試作はアドホック署名済みarm64 ZIP `826676b300d207ae03475abea154757c3c6a53af26be322c70a0eec6b291de74` から展開し、署名検証後に起動した。両候補でAppKitの窓とReskiaの外枠・エディター・部品を有効にし、試作では `PRODUCER_NATIVE_SEQUENCE=1` と `PRODUCER_NATIVE_BAND_ROW=1` を使い、先行して移したCC・Tempo・TimeSig・Marker・Lyric・Groovesも有効にした。Macの音声デバイスを切り離した診断条件を両候補に適用した。[比較基準](macos-juce-retirement-baseline-2026-11-30.md) · [音声デバイスの診断条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

`S4 Integration.pro`（`9fbdf50b599b3c1fc1ae89fdd6bc462fbc787495766036e289cef99a181b642a`）、`Embedded.sgp`（`c7357e51ef503ddf87a02d91e8b89cc9cc846910912abc4232116ac8e741d655`）を候補ごとの作業コピーで開いた。UI設定は `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15`。最初の試作ではSequenceがない文書に専用ビューが接続されず、専用PNGを生成できなかった。試作の接続条件を、移行済みの時刻行も認識する形に変更し、`Embedded.sgp` で専用ビューを起動した。ルーラー、Bands行の背景と選択、継承ラベルを同じNSViewで描く。見出しとBand Propertiesは移行中のホストが提示する。[専用ビューと編集データ](../../apps/desktop/src/editors/Timeline.cpp) · [既存のBand選択と編集](macos-reskia-timeline-harmony-tracks-2026-11-29.md)

| 操作 | 照合結果 |
| --- | --- |
| TreeからEmbeddedを開き、Bands行の `(330, 314)` ptからF11 | 編集位置は両候補とも448 tick。Band Propertiesの `Harmony Signal` を選んで入力した文字をEscで取り消した。 |
| `Harmony Signal Alternate` をTabで確定、保存、Undo、Redo、別起動 | UndoのSGPは入力と全バイト一致。両候補の保存SGPは `146f4b8cd9bc73b58673ca9fbc30f55dafe3dfbc3b555d9891a8f5f6c1b7f802`。独立RIFF読み取りで `UNAM` のみ変更し、別起動のPropertiesに同じ名前を表示した。Projectは `filh` のEmbedded参照のファイル日時・サイズのみ更新し、他の参照ファイルは一致した。 |
| 空の拍 `(382, 314)` pt、水平ズーム6回、スクロール | 編集位置2112 tick、拡大後の倍率1.430511と左端1558 tick、ドラッグ後の左端14,028 tickが両候補で一致した。空の拍の選択と、スクロールして過去のBand名を表示する状態を採取した。 |
| 標準画面と専用PNG | 浮動Propertiesと離れた行の26,880画素を比較した。基準で1,034、Band選択で1,029、変更・別起動で各1,599、空の拍で1,604、拡大・横スクロールで各1,564画素のRGB差があり、比較領域の罫線3,300画素と選択塗り420画素は一致した。差はラベル近辺に現れた。専用PNGは `781dd4bae1480a3e015fc3041d28c2a536eada6893e3e4ffc8deee8725ea589f`。 |

0〜6,144 tickの範囲WAVは、両候補の編集前後4本とも48 kHz・ステレオ192,000フレーム、SHA-256 `bf04ac8c0e183243478bdfdecaa0195b90b5d3b1bcc0c35bd82300534847aceb`。試作のReleaseの全160 CTest、Bandの途中候補までを含む互換Releaseの159件が成功した。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `native-timing-no-sequence/` と `band-lane-tests/s4-*-direct/{edit,reopened}/`、`band-lane-tests/{verified,pixels,wav}.json`。Bandの演奏切替を含むCore Audio、専用ビュー接続条件を変えた後の他の時刻行とSequence、同拍に複数のBandを置く場合の件数表示と負の時刻の拾い上げを引き継ぐ。
