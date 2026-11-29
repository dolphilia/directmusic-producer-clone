# W98-04 MDI子窓と浮動Properties

2026-11-29 JST。Windows 98 SEのDirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。本体最大化、Project Tree左固定、すべてのツールバーを表示。読み取り専用CDから `C:\W98\W9804\QuickStart\` に入力5ファイルを複製した。原版で開く前にVMを通常終了し、ゲストディスクを読み取り専用で検査した。全ファイルがISO内の入力SHA-256と一致した。Segment `heartland` とStyle `DemoStyle` をこの順に開いた。保存コマンドや演奏は行わず、子窓とPropertiesの描画を確認した。後の通常終了時に4素材の全バイト一致とProjectの2846→3006バイトへの変化を確認した。[作業コピーの採取前SHA-256](../../local/evidence/win98-producer-screenshots/W98-04/2026-11-29/quickstart-guest-before.sha256) · [採取後SHA-256](../../local/evidence/win98-producer-screenshots/W98-04/2026-11-29/quickstart-guest.sha256) · [ゲストと採取方法](windows-98-producer-w98-00-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-04-010〜014 | 最大化されたStyleの名前は本体キャプションに入り、子窓の3ボタンはメニュー行右端にある。Window → Tile HorizontallyでStyleが上、Segmentが下になり、Tile VerticallyでStyleが左、Segmentが右。CascadeではStyleがSegmentの右下に重なった。非アクティブの子タイトルは灰色、前面のStyleは青色。 |
| W98-04-020〜025、090 | Cascade後のStyleタイトルを右約36 px、下約26 pxへ移した。解放前に点描枠だけが動き、解放後に背面のSegmentが多く見える。Style子窓の右下角を左上へ引くと、点描矩形が縮み、解放後に右端と下端が縮んだ。Pattern一覧には縦スクロールが見える。 |
| W98-04-030〜035、091 | Styleの最小化ボタンの押下中と解放後を採取。解放で左下に最小化欄が現れ、Segmentが前面となる。最小化欄の復元の押下中と解放後を採取。Styleは移動・リサイズ後の位置へ復元。最大化ボタンの解放後はStyleがMDI領域を使い、子窓の操作ボタンがメニュー行に移った。 |
| W98-04-040〜043、092 | Style前面でF11を押すとStyle Propertiesが浮動した。背面のStyleを保ったままTreeのheartland論理行をクリックすると、PropertiesだけがSegment／Loop／Info／Boundaryを持つheartland Segment Propertiesへ変わる。続けてEnterで背面の文書も切り替わった。Infoをクリックして入力欄、Version、Edit GUIDを表示した。 |
| W98-04-044〜048、093 | Propertiesのタイトルを右上へドラッグし、解放前の点描枠と移動後を採取。位置は左上約(334,240)から約(378,133)へ。TimelineをクリックしてもPropertiesは手前に残り、Alt+WでWindowを操作できた。数字2でStyleを前面にすると、同じパネル座標でStyleタブに戻った。Transportの対象はheartland。 |
| W98-04-049〜052 | メニュー行のStyleの×を押下して解放するとSegmentが残り、Propertiesは再びSegmentのInfoを表示した。子のRestoreを押すとSegmentが独立した子タイトルを持つ通常サイズへ戻り、Propertiesは手前を保った。Propertiesの×でパネルのみ閉じた。 |

## macOSで比較する箇所

WGUI-08-03の2文書とPropertiesを、同じ左固定Tree、文書2件、停止状態で比較する。子窓を通常・最小化・最大化にしたときのタイトルと操作ボタン、Cascade／左右／上下でのアクティブ順、移動・サイズ変更の表示を照合する。Treeの選択だけを変えた場合、Windowで前面を切り替えた場合、子窓を閉じた場合の3通りで、前面文書・Propertiesのタブと対象・Transportを別々に記録する。フレームバッファでは主窓と浮動窓が同時に見えるため、Mac側もウィンドウ個別に加えてデスクトップ全景を比較に使う。[WGUI-08-03](wgui-08-03-2026-11-20.md) · [既存の原版MDI観測](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md) · [Macの子窓](reconstruction-gui-mdi-2026-11-11.md) · [MacのProperties](macos-appkit-properties-2026-11-29.md)

## 証拠と次の操作

原図30点、詳細4点。作業先 `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-04/2026-11-29/` と、CT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-04/2026-11-29/` でサイズ・SHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-04/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-04/2026-11-29/archive.sha256)

次はW98-05。Propertiesを閉じた状態からFile → Close Projectで作業コピーを閉じ、File → Newを開く。作成先は `C:\W98\W9805\` に分離する。初期画面の既定値から記録する。
