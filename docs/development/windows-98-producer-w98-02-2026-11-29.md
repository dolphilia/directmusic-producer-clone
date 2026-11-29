# W98-02 ツールバーの浮動、再固定と段送り

2026-11-29 JST。Windows 98 SEの原版DirectMusic Producer 5.3.0.900、800×600 px・16ビット・96 DPI。読み取り専用CDのQuickStartを `C:\W98\W9802\QuickStart\` に5ファイルまとめて複製した。専用コピーをFile → Open Projectから開き、ルート展開後に `heartland.sgp` を選びEnterでSegmentを最大化表示した。座標は全景のゲストpx。左ボタンとPS/2の相対移動を別の入力で送り、候補が描画された状態でQEMUフレームバッファを読み取ってから解放した。[採取基準](windows-98-producer-w98-00-2026-11-29.md)

| 図ID | 操作と観測 |
| --- | --- |
| W98-02-010〜015、090、091 | 最大化時のStandardの細い右端（約218,56）で押し、作業領域（約512,448）へ移動。太い点描の矩形が出る。解放後は左上約(290,413)の浮動ツール窓。Standardのタイトル、×、8ボタンの1段を確認した。元の上辺から1段分が消え、Segmentの上端が30 px上がった。 |
| W98-02-016〜023、092 | 浮動タイトルを持ってy≈518へ動かすと太い枠を表示し、y≈554では下側に細い枠へ変わる。解放するとStatus Barの上、y≈523に再固定。右端をつかんで下辺の中で左へ移動できる。続けて右端を作業領域経由でメニュー直下へ引くと浮動枠から細い固定枠になり、解放後はBookmarksと同じ上段に並ぶ。 |
| W98-02-030〜037、093 | TransportのTempo入力左側（約266,84）をつかみ、作業領域で浮動化。タイトルはTransport Controls。Segment選択とテンポ、停止中のコントロールを保持した。×を押したままの状態と解放後を採取。Viewのチェックが外れ、再表示すると同じ位置に浮動窓が戻った。浮動タイトルのダブルクリックで再固定した。 |
| W98-02-040〜047、094 | ViewのBookmarksをオフ／オンにするとStandard右に並ぶコンボとアイコンのバーが消える／戻る。右端をつかみ浮動枠を出してEscを押すと、解放前に枠が消え、解放後も配置を保持。別の試行では浮動化し、ダブルクリックで元の上段に戻った。 |
| W98-02-050〜058 | 本体を復元し、右下のサイズグリップを左へ動かした。幅600 pxと473 pxではStandardとBookmarksが同段で見え、383 pxではBookmarksとTransportの末尾が見切れた。幅213 pxではメニューが2段になり、BookmarksがStandardの下へ移った。幅601 pxへ戻しても、さらに最大化しても独立段を保った。境目の幅は383 pxと213 pxの間で、この回は1 px単位の追試をしていない。 |
| W98-02-060〜065 | 独立段のBookmarks右端から浮動化し、本体をAlt+F4で終了。Windowsを通常終了した後にUTMを停止して起動し直した。原版を起動すると、QuickStartルートのみが開き、Bookmarksは終了前と同じ左上約(270,331)に浮動した。heartlandを開き直して浮動タイトルをダブルクリックすると、直前の独立段へ戻った。 |
| W98-02-070〜072 | 上辺のStandardから離れた空白（約488,56）を押し、作業領域へ動かして解放した。この位置では候補枠が現れず、配置を保った。 |

UTM停止後にFATを読み取り専用で検査し、ISO内の5ファイルと、操作後のゲスト側の5ファイルについてSHA-256を取得した。付属素材4点は全バイト一致。Projectは2846→2992バイトだった。明示的なSaveや演奏は実施していない。以前のWindows原版調査でも終了時に作業用 `.pro` の更新を観測している。今回の収録に検査後のProjectを含める。[入力SHA-256](../../local/evidence/win98-producer-screenshots/W98-02/2026-11-29/quickstart-source.sha256) · [ゲスト検査後のSHA-256](../../local/evidence/win98-producer-screenshots/W98-02/2026-11-29/quickstart-guest.sha256) · [既存の終了時照合](../../legacy/windows/docs/analysis/original-gui/ui-01-project-tree-docking.md#仕切りと再固定の途中)

## macOSで比較する箇所

WGUI-08-02のMac C++ワークスペースで、つかめる細い端、バー外の空白、候補枠、境界をまたぐ枠の変化、作業領域上の浮動窓と×、Viewのチェック、同じ座標での再表示、上辺・下辺への再固定を照合する。段送りは同じ表示項目と同じ出発配置で幅を往復し、狭める前、見切れ、段送り後、再拡大時の編集領域を採る。画面のpxとMacのptを別記する。macOSの既存観測の幅は900 pt等の別条件なので、ゲストの213／383 pxをそのままMac側の閾値に使わない。[WGUI-08-02の実施記録](wgui-08-02-2026-11-20.md) · [旧Windows原版のバー調査](../../legacy/windows/docs/analysis/original-gui/ui-01-toolbar-docking.md) · [Macのワークスペースとバー](macos-reskia-workspace-bars-2026-11-29.md)

## 証拠と次の操作

原図48点、詳細5点。作業先は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/win98-producer-screenshots/W98-02/2026-11-29/`。CT2000X8の `archive/2026-11-29/scratch/win98-producer-screenshots/W98-02/2026-11-29/` にコピーし、サイズ・SHA-256を照合した。[図索引](../../local/evidence/win98-producer-screenshots/W98-02/2026-11-29/figure-index.jsonl) · [収録マニフェスト](../../local/evidence/win98-producer-screenshots/W98-02/2026-11-29/archive.sha256)

次はW98-03。専用コピーからheartlandを開いて左固定のProject Treeを確認する。仕切りの押下後に候補線を記録し、幅の変更を採った後に上端から浮動化して右側へ固定する。
