# W98-06 原版で使われる共通コントロール

2026-11-29 JST。Windows 98 SEのDirectMusic Producer 5.3.0.900で、英語・800×600 px・16ビット・96 DPI。本体最大化、Tree左固定。 `C:\W98\W9806\QuickStart\` を作業コピーに使った。初めて開く前に、通常停止したVMのディスクを読み取り専用で検査し、5ファイル全てがISO内の入力と同じSHA-256であることを確認した。原版のStyle Designer、Pattern Part Properties、Segment Lengthを実際に操作した。進捗の例は同じVMのW98-05で採取済みの全景を、同じSHA-256のまま参照した。後の読み取り専用検査でDemoStyle.stpを含む付属素材4点が全バイト一致し、Projectは2846→3116バイトと確認した。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-06/2026-11-29/quickstart-guest-before.sha256) · [採取後SHA-256](../../local/evidence/win98-producer-screenshots/W98-06/2026-11-29/quickstart-guest.sha256) · [採取基準](windows-98-producer-w98-00-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-06-010〜016、090 | StyleのName列の見出し、列と行の境界、選択行を取得。Name見出しを押して解放した試行では順序を保った。PatternBの選択は全行の青と点描枠、フォーカスをコンボやチェックへ移すと灰色。StandardのNewに静止して `New (Ctrl+N)` のツールチップを採取した。 |
| W98-06-020〜025、091 | Bandsのコンボを開くと2項目。Escで閉じた後も選択はDemoMIDIBand。閉じたコンボでDownを押すとDemoMIDIBand2、Defaultは未チェック。Upで元の選択に戻した。Tempoの上側スピン押下で87.00→88.00。解放後にテキスト選択を保ち、87.00を入力してTabで離れた。 |
| W98-06-030〜036、093 | DemoStyleのPatternsを展開してPatternAを開き、Part 4のヘッダーを選んでF11。Note ColorのUnselectedを押すとWin98の英語Colorダイアログが開く。Define Custom Colorsで色平面、明度帯、HSL／RGB入力を展開する。原色RGB (0,0,190) からシアンRGB (0,255,255)を選び、Escで取消し。開き直して元のRGB (0,0,190)を確認した。 |
| W98-06-040〜047、092 | heartlandのSegment PropertiesでLengthの8 Barsボタンを押し、保持中の凹みと点描フォーカスを採取。Number Measures選択時はClocktimeの数値欄が無効。Clocktimeを押下中は元のラジオ選択を保ち、解放で切り替わってMeasuresが無効になった。Display pick-up barの押下と解放でチェックの変化を採取した。EscでPropertiesに戻り、8 Barsを保持した。 |
| W98-06-050〜055、094 | 展開したTreeの縦スクロール下矢印を押すと押下中に先頭行が移った。Timelineの水平つまみを押し、ドラッグ中に先頭の表示が小節1から3へ移り、解放後も保持した。 |
| W98-06-060〜062、070、095 | Tempoを元の数に戻した後も、閉鎖でDemoStyle.stpの保存確認が出た。Noで破棄し、同じファイルを開き直すと87.00とDefaultのチェックを確認した。Saving Projectの青いブロックと空き幅は、W98-05-051の原図を070に割り当て、ステータス部分を095として切り出した。 |

## macOSで比較する箇所

チェックとラジオの押下から確定まで、フォーカス枠、無効な数値欄、コンボリストとEsc、スクロール矢印とつまみの移動、色ダイアログの展開と取消しを、対応するMac C++版の実画面で照合する。ツールチップはWGUI-08-02のStandard、閉鎖とLengthの各状態はWGUI-09-01・09-03の操作に対応する。色のRGB値、ゲストの16ビットフレームバッファの画素、Macスクリーンショットの見た目は、それぞれ記録する。進捗は作業の種類と表示タイミングを併記する。[Macの共通部品](macos-reskia-controls-2026-11-29.md) · [Macのノート色](macos-reskia-note-colour-2026-11-29.md) · [Macの進捗表示](macos-reskia-progress-bars-2026-11-29.md) · [旧Windows原版のノート色](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-note-color.md)

## 証拠と次の操作

全景38点、詳細6点。全景のうち1点はW98-05-051と同一。作業先 `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-06/2026-11-29/` とCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-06/2026-11-29/` をサイズ・SHA-256で照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-06/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-06/2026-11-29/archive.sha256)

次はW98-07。W98-06のProjectを閉じ、専用コピー `C:\W98\W9807\QuickStart\QuickStart.pro` のheartlandを開く。F11でSegment Propertiesを出し、初期値から4ページを採取する。
