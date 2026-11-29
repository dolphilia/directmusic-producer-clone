# W98-10 Sequence Partとノートの選択・編集

2026-11-29 JST。Windows 98 SEのDirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。本体最大化。W98-05で保存した4ファイルと同じSHA-256の専用コピー `C:\W98\W9810\UI98Cases\` からDemoMIDI.sgpを開いた。鍵盤と複数Partが見えるよう、ViewでProject Tree、Standard Toolbar、Transport Controls、Status Barをオンにした。停止中、4/4、約96 px／小節。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-10/2026-11-29/input-files.sha256) · [素材の生成](windows-98-producer-w98-05-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-10-010〜013、020〜022、110 | PChannel 4を展開し、PChannel値とNameの `0 Ac. Grand Piano` をPart Propertiesで確認。第1小節後半のC5では中央に四方向矢印が出た。選択時は赤、未選択時は青。ノートのVelocityは90、Start 1:2:4:13、End 1:4:4:10、Belongs to Beatは1:2。 |
| W98-10-030〜036 | Snap ToのGridを確認し、C5中央を押して約24 px右へ移動。押下、保持中、解放後を撮った。解放後も位置を保持。EditのUndoで元の位置へ戻り、Redoで移動が再現された。続く試行の前に再度Undoした。 |
| W98-10-040〜045、111 | 左端を指し、専用水平カーソルと左側だけが伸びる表示を採取。保持中にEscを押してから解放したが、Startは1:2:3:13に変わり、Endは元の値を保った。EditのUndoで元へ戻した。 |
| W98-10-050〜062、112 | Ctrl+EでNoneに切り替え、メニューのチェックを確認。右端の水平カーソルは左端用と反対側に境界マークが見える。右へ20 px伸ばして解放すると、開始時刻を保ったままEndは2:1:3:74になった。続けてNoneの中央ドラッグ中にEscを押した試行でも移動が残り、Undoで右端編集直後の状態へ戻した。 |
| W98-10-070〜074、113 | 空セルから矩形を引くと点描枠と複数ノートの赤表示が現れた。Sequence Propertiesでは共通のVelocity 90を表示し、異なる音程や時刻はダッシュにした。小節2→4のルーラー範囲では小節2〜3が反転し、ノートの赤い選択は解消した。 |
| W98-10-080〜088、114 | Part 4の楽器ボタンにOpen Band Editor、Insert New Instrument、Locate Bandがある。鍵盤のC5の押下・解放と縦拡大を採取した。PChannel 5を開いて縦スクロールするとPart 4と5が同時に見える。Part 4下端の仕切りを引くと下端が約39 px下へ移動し、2つのPartが異なる高さで見えた。隣のPart 5を選択するとPropertiesはPChannel 5、35 Fretless Bassに変わった。 |
| W98-10-100〜104 | Save DemoMIDI.sgpを実行した後、Alt+F4で原版を終了したところMFC42.DLLでinvalid page faultが出た。エラーを閉じ、Windowsを通常終了して内蔵ディスクから保存物を採取。VMの再起動後に同じProjectを読み直し、PChannel 4のC5を選択してF11。Start 1:2:4:13とEnd 2:1:3:74の保持を確認した。 |

RIFFのノートは前後とも646件。変化はPChannel 4・MIDI 60の1件で、論理開始1,344 clocks、オフセット13、Velocity 90を保ち、長さが1,533→2,173 clocksになった。したがって右端の編集は保存され、Undoした中央と左端の変更は保存結果に残らなかった。他の2件のSGPはバイト一致した。鍵盤への入力と停止表示は採取したが、音の録音・聴取は未確認。[保存物SHA-256](../../local/evidence/win98-producer-screenshots/W98-10/2026-11-29/saved-files.sha256) · [保存ノートの差分](../../local/evidence/win98-producer-screenshots/W98-10/2026-11-29/note-diff.json)

## macOSで比較する箇所

WGUI-11-01〜03で、Grid／Noneの同じ操作順、左右端と中央のカーソル、押下・保持・解放の描画、EscとUndo後の状態を比較する。Win98の今回の条件ではEscの後に編集が残ったため、MacでのEscの実行結果は仕様判断と原版の観測を区別して記録する。GroupとPChannel、鍵盤の縦倍率、Partの個別の高さ、矩形・ルーラーの違い、ノートPropertiesの混在欄を照合する。[現行WGUI-11](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-11-ノートccclipboard) · [旧WindowsのノートとCCの捕捉](../../legacy/windows/docs/analysis/original-gui/seg-07-08-drag-viewport.md) · [MacのSequence](macos-reskia-sequence-2026-11-29.md)

## 証拠と次の操作

原図48点、詳細5点、入力と保存物各4点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-10/2026-11-29/`。CT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-10/2026-11-29/` とサイズ・SHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-10/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-10/2026-11-29/archive.sha256)

次はW98-11。Propertiesと作業コピーを閉じ、W98-05の保存物とバイト一致する `C:\W98\W9811\UI98Cases\` のDemoMIDIを開く。PChannel 4を展開し、空のCC欄で右クリックしてAdd New CC Trackへ進む。このケースもコンパクトなView設定を使う。
