# W98-09 ルーラー、拍子、ズームとスクロール

2026-11-29 JST。Windows 98 SEのDirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。本体を最大化し、全ツールバーと左固定のTreeを表示した。W98-08で作ったTrackStudyフォルダーを `C:\W98\W9809\TrackStudy\` に複製した。作業コピーの3ファイルは開く前に読み取り専用で取得した。TracksMain.sgpとSegment1.sgpは前ケースの最終保存と一致。TrackStudy.proは原版を終了する前の複製で、終了後に取得したW98-08側のProjectファイルとはハッシュが異なる。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-09/2026-11-29/input-files.sha256) · [作成元と比較条件](windows-98-producer-w98-08-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-09-010、020〜027、090 | 先頭の4/4を保ち、TimeSigの第4小節を右クリック → Insert。Change Time Signatureで6/8・1拍3グリッドにした。第4小節の境界はx=531–532付近に残り、小節幅が96 pxから72 pxに変わった。トラック領域の目盛りも境界の両側を採取した。 |
| W98-09-030〜038、091 | Tempoを追加するとTimeSigの上に1–32: Tempoが現れ、先頭は120.00。第2小節第3拍にInsertを行い、96.50に変更した。時計ボタンで秒／小節の2段が表示される。境界の前後で位置を指定した図のOffsetは6.575 s、6.730 s。Iの拡大では第4小節の境界をほぼ同じx位置に保持し、4/4／6/8の小節幅は120／90 pxになった。Oで元の倍率に戻った。 |
| W98-09-040〜047 | 水平つまみを右に引くと、第4小節の実イベントを残した段階を経て最終の第12小節へ到達した。右端では96.50と6/8が薄いラベルで見えた。縦つまみを下へ引くと上部のTempoとTimeSigが画面外になり、鍵盤の下にCC欄のNo CC Tracksを表示。縦横のつまみを元へ戻すと先頭を再表示した。 |
| W98-09-050〜055、092 | TimeSigヘッダーと時間領域の境界をドラッグすると、Treeの外側の仕切りを保ったまま、内側の境界がx≈243→310へ移った。行境界付近を縦にドラッグした試行では行高を保持した。Sequence末尾のボタンで折りたたみ、同じボタンで再展開した。 |
| W98-09-060〜065、093 | 本体だけを復元し、右下グリップを使い高さ約509 px、幅601→533 pxとした。幅533 pxではTimelineに横スクロールが必要になった。第4小節の6/8が左端近くにある場面と、そこを通過して薄い6/8が現れる場面を採取した。再最大化して先頭へ戻した。 |
| W98-09-070〜072 | FileからTracksMainとProjectを保存し、Windowsを通常終了。停止中に保存ファイルを採取した。別起動でTracksMainを開くとTempo、拍子、広げたヘッダー、展開状態が復元された。秒ルーラーは非表示、Transportは開始位置の120.00。 |

保存した `tetr` は0 clocksに120.00、4,608 clocksに96.50。 `tims` は0で4/4・4分割、9,216 clocksで6/8・3分割。ファイルの照合と画面の復元を確認した。発音と再生中の時刻は扱っていない。[保存物SHA-256](../../local/evidence/win98-producer-screenshots/W98-09/2026-11-29/saved-files.sha256) · [Tempoと拍子のRIFF検査](../../local/evidence/win98-producer-screenshots/W98-09/2026-11-29/timeline-values.json)

## macOSで比較する箇所

WGUI-10-01・10-04で、同じ開始小節、拍子切替位置、時間軸の倍率、スクロール範囲を揃えてMac C++版を比較する。イベント本体と先行値の薄いラベル、秒表示と小節番号、縦スクロール時のルーラーと鍵盤、折りたたみボタンをそれぞれ確認する。既存のWindows 11調査は、別素材と別表示条件の内側境界ドラッグで列幅が変わらなかったと記録している。今回のWin98ではTimeSigの内部境界で列幅が変わり、別起動でも保持された。比較時はつかみ位置と境界の前後座標を記録する。[WGUI Timelineの計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md#wgui-10-timelineの表示と時間変換) · [旧Windowsの拍子境界](../../legacy/windows/docs/analysis/original-gui/seg-03-09-meter-viewport.md) · [旧Windowsのヘッダー](../../legacy/windows/docs/analysis/original-gui/seg-04-headers-groups-scroll.md) · [Macのルーラー](macos-reskia-timeline-ruler-2026-11-29.md)

## 証拠と次の操作

原図41点、詳細4点、入力と保存物各3点。作業先 `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-09/2026-11-29/` とCT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-09/2026-11-29/` をサイズとSHA-256で照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-09/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-09/2026-11-29/archive.sha256)

次はW98-10。W98-05の保存物と全バイト一致する `C:\W98\W9810\UI98Cases\` のDemoMIDI.sgpを使う。PChannelの違うSequenceを開き、ノートの通常・選択とドラッグの入口を確認する。W98-11にも別の検証済み複製を用意した。
