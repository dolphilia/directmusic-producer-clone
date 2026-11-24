# UIF-02-03 Timelineの縦スクロールバーと右下の交差

2026-11-13（日本時間）。Timelineの縦スクロールバーを17 pt幅にし、ルーラー直下から横ズームの縮小ボタンまで揃えた。4/4、20小節、PChannel 1・2を展開し、PChannel 10を閉じた合成Segmentで、上端と下端への移動を照合した。

SEG-02・03の小さい画面ではSequenceの下が隠れ、SEG-06の第1・第2 Part展開時には第10 Partが表示範囲から外れる。原版の右レールは約17 px幅でルーラー直下から始まり、下矢印の真下に縮小ボタン、左隣に拡大ボタンが並ぶ。全行が収まる画面にも溝を満たすつまみがある。これらは原版画像からの観測（O）。矢印の刻み、溝のページ量、キー操作の結果は本文に記録がない。[通常サイズ](../../legacy/windows/docs/analysis/original-gui/figures/seg-01-26-sequence-expanded.jpg) · [2 Part展開](../../legacy/windows/docs/analysis/original-gui/figures/part-24-expand-two.jpg) · [2 Part折りたたみ](../../legacy/windows/docs/analysis/original-gui/figures/part-35-collapse-two.jpg)

合格条件は17 ptの右レールがルーラー直下から下段の上まで続き、右下の縮小ボタンと縦に揃うこと。矢印・長押し・溝・つまみ・キー・ホイールで縦方向に移動し、横位置、ルーラー、Partごとの鍵盤位置を保つこと。上下端への到達、折りたたみ後の全範囲表示、1280 ptと狭く低い画面での操作、横ズームの終端保持を確認する。表示操作前後で入力ファイルのSHA-256が一致すること。

変更前のReleaseでは、丸いつまみの縦バーがTimelineの全高を使い、下矢印がズームボタンの横にあった。横位置6144 ticksで右バーをドラッグすると縦位置91 ptへ進み、第10 Partと第2 PartのCC行が表示された。ルーラーと横位置は保持された（L）。[変更前の上端](../../local/evidence/ui-fidelity/UIF-02-03/before-top.jpg) · [変更前の下端](../../local/evidence/ui-fidelity/UIF-02-03/before-scroll-bottom.jpg) · [変更前のRelease](../../local/evidence/ui-fidelity/UIF-02-03/before-release.sha256)

## 実装と比較条件

横バーと縦バーで角形のつまみ、溝、小さい矢印の描画を共用した。縦バーは全行表示時にも置き、つまみは溝を満たす。上下矢印には `Scroll Up`／`Scroll Down` の名前を付け、押下で動くようにした。縦のページ量は固定のルーラーと下段を除いた高さで計算する。矢印の16 pt刻みと押し続けたときの反復はMac側で使うJUCEの設定（I）。下段の横バーとズームをViewportの下端に置き、時間領域は縦レールまで使う。比較画像は左から原版、変更前、変更後で、各列は上端と下端の切り出し。[右レールと交差部の比較](../../local/evidence/ui-fidelity/UIF-02-03/rail-comparison.png) · [共通描画](../../apps/desktop/src/appearance/ProducerLook.cpp) · [Timelineの配置と入力](../../apps/desktop/src/editors/Timeline.cpp)

途中のReleaseではホイールが縦レール上で動いた一方、グリッド上では位置が変わらなかった。Canvasが受けたイベントをViewportのハンドラーへそのまま渡していたため、ハンドラーの送信元の判定で処理されなかった。Viewportの移動処理を直接呼び、グリッド上での縦移動を確認した。鍵盤上は従来のPartごとの音高スクロールを通る。[操作記録のfirstPassとfinal](../../local/evidence/ui-fidelity/UIF-02-03/accessibility.json)

macOS 15.6.1、Apple Silicon、Retina 2×。全9段のツールバーを表示し、1280×828 ptと900×638 ptで採取した。原版の `part-24` と同じく約150論理単位／小節から開始した。MacではUIF-02-01の合成Projectをコピーし、Segment1のBand Trackを取り除いた。比較用アプリには専用のBundle Identifierと名前を付け、ad-hoc署名した。最終コピーと製品ビルドは一時ファイルから署名を除き、`__LINKEDIT` の仮想サイズ欄を正規化して一致を確認した。[入力生成](../../local/evidence/ui-fidelity/UIF-02-03/prepare-input.py) · [初期設定](../../local/evidence/ui-fidelity/UIF-02-03/initial.settings) · [最終バイナリ](../../local/evidence/ui-fidelity/UIF-02-03/after-release.sha256) · [署名差の照合](../../local/evidence/ui-fidelity/UIF-02-03/signature-check.json)

## Releaseでの受入結果

| 操作 | Macで確認した結果（L） |
| --- | --- |
| 1280 ptで上下矢印、長押し、つまみ | 下矢印1回で0→16 pt、上矢印で0へ戻った。下矢印650 msで下端91 ptに達した。つまみを上下へドラッグして両端に到達。下端では第2 PartのCC行と第10 Partを表示した。[上端](../../local/evidence/ui-fidelity/UIF-02-03/final-scroll-top.jpg) · [下端](../../local/evidence/ui-fidelity/UIF-02-03/final-scroll-bottom.jpg) |
| 縦バーのキーとホイール | Tabで縦バーにフォーカスし、Downで16 pt、Endで91 pt、Homeで0 pt。グリッド上で下→上のホイール入力を送ると91→0 ptに移動した。縦レール上からも上端へ戻った。第1 Part鍵盤上の上下ホイールでは音高スクロール値だけが60→61→60となった。第2 Partは60を保持した。 |
| 900×638 ptのページと下端 | Page Downと下側の溝クリックがともに0→210 pt。Endで292 pt、Page Upで82 pt、Homeで0 ptに戻った。子窓を通常サイズに戻してつまみを下へ動かすと、下端324 ptで第10 Partを表示した。[ページ送り](../../local/evidence/ui-fidelity/UIF-02-03/final-900-page.jpg) · [最大化した子窓の下端](../../local/evidence/ui-fidelity/UIF-02-03/final-900-bottom.jpg) · [通常サイズの子窓の下端](../../local/evidence/ui-fidelity/UIF-02-03/final-900-child-bottom.jpg) |
| 1280 ptへ戻して第2 Partを折りたたむ | 縦位置は91→0 ptとなり、第1 PartのCC行と第2・第10 Partを同時に表示。全長のつまみが残り、下矢印を押しても縦位置は0。第2 Partを再展開できた。[全行が収まった状態](../../local/evidence/ui-fidelity/UIF-02-03/final-fits.jpg) |
| 右下の横ズーム | 150 pt／小節で横バーを右端へ動かし、縦レール下の縮小ボタンを押した。横位置は41,144.3→36,070.4 ticks、小節幅は150→120 pt。表示幅991 ptを足した右端は両方とも61,440 ticks。拡大で元の横位置へ戻った。[縮小前](../../local/evidence/ui-fidelity/UIF-02-03/final-horizontal-end.jpg) · [縮小後](../../local/evidence/ui-fidelity/UIF-02-03/final-horizontal-zoom-out.jpg) |

縦操作中の横位置は6144 ticksを保持した。1280 ptの上端と下端では、ルーラー内の1750×27 Retina pxの切り出しが一致した。編集カーソルは0 ticksでTransportは停止。通常終了後の設定には横位置6144 ticksと第1・第2 Partの展開が残り、Projectと両SegmentのSHA-256は採取前後で一致した。ReleaseのビルドとCTest 144件が成功した。[操作と測定の照合](../../local/evidence/ui-fidelity/UIF-02-03/verification.json) · [再計算手順](../../local/evidence/ui-fidelity/UIF-02-03/verify.py) · [入力のSHA-256](../../local/evidence/ui-fidelity/UIF-02-03/input.sha256) · [CTest](../../local/evidence/ui-fidelity/UIF-02-03/ctest-release.log)

縦バーと右下の交差部を受け入れた。原版の溝の色と反復間隔は近似のまま。ホイールはComputer Useで観測し、物理トラックパッドの慣性と方向は実機で追試する。次はUIF-02-04でProject Treeの右境界を照合する。[次の原版観測](../../legacy/windows/docs/analysis/original-gui/seg-14-trigger-drag.md) · [境界を広げた画像](../../legacy/windows/docs/analysis/original-gui/figures/con-04-tree-divider.jpg)

## SEG-06の画像確認

本文順に28枚を一覧で目視し、縦レールに関わる `part-24` と `part-35` は右端を拡大した。鍵盤操作、Part作成と楽器メニューの画像は対応する後続ケースへ引き継ぐ。SEG-02・03の8枚の状態は前回記録の一覧にある。[一覧1](../../local/evidence/ui-fidelity/UIF-02-03/original-contact-1.jpg) · [一覧2](../../local/evidence/ui-fidelity/UIF-02-03/original-contact-2.jpg) · [一覧3](../../local/evidence/ui-fidelity/UIF-02-03/original-contact-3.jpg) · [一覧4](../../local/evidence/ui-fidelity/UIF-02-03/original-contact-4.jpg) · [原版資料と画像のSHA-256](../../local/evidence/ui-fidelity/UIF-02-03/original.sha256) · [前回の8画像](ui-fidelity-uif-02-02-2026-11-13.md#原版8画像の照合先)

| 原版画像（O） | 読み取った状態 | 照合先 |
| --- | --- | --- |
| `part-04-two-note-baseline.jpg` | 再読込直後。鍵盤と上下の虫眼鏡、C5・D5、空の CC 行 | UIF-03 |
| `part-05-pitch-up.jpg` | 鍵盤の上矢印を1回押した後。鍵盤とノートが1半音分下へ移動 | UIF-03 |
| `part-06-vertical-zoom-in.jpg` | 縦ズームを1段上げた後。C5–D5 の間隔が24 px | UIF-03 |
| `part-09-add-context.jpg` | Sequence コンテキストメニューに Add Sequence Part(s) が表示される | UIF-03 |
| `part-10-add-menu.jpg` | Add New Part の初期状態。PChannel 2、unused、Create New Part、Close | UIF-03 |
| `part-11-used-pchannel.jpg` | 1 に下げた状態。右側も1になり PChannel is used と表示 | UIF-03 |
| `part-12-close-before-create.jpg` | 作成前の Close 後。TimeSig と第1パートだけが残る | UIF-03 |
| `part-15-create-two.jpg` | 第2パート作成直後。新しい行が折りたたまれて現れ、数値欄は3 | UIF-03 |
| `part-21-pchannel-ten.jpg` | 数値欄に10を入力。右側にも10が表示され、状態は unused | UIF-03 |
| `part-22-create-ten.jpg` | 第10パート作成直後。第2パートの下に行が加わり、数値欄は11 | UIF-03 |
| `part-23-three-parts.jpg` | Close 後。1、2、10のパートが上から順に並ぶ | UIF-03 |
| `part-24-expand-two.jpg` | 第1・第2パートが同時に開く。縦スクロールで下側を表示できる配置 | UIF-02-03 |
| `part-25-audition-two.jpg` | 第2パートの鍵盤クリック後。第2ロールが淡黄色になり Voices は1 | UIF-03 |
| `part-26-collapse-one.jpg` | 第1パートだけ折りたたんだ状態。第1の音は青い細線、第2は鍵盤付き | UIF-03 |
| `part-34-insert-two.jpg` | 第2パートの C5 を挿入。折りたたまれた第1パートの2音も見える | UIF-03 |
| `part-35-collapse-two.jpg` | 第2パートも折りたたんだ状態。挿入した音はその行の赤い短線 | UIF-02-03 |
| `part-36-expand-ten.jpg` | 第10パートの展開直後。左に打楽器名の縦リスト、下に No CC Tracks | UIF-03 |
| `part-38-insert-ten.jpg` | 第10パートの C5 行にノートを入力した状態 | UIF-03 |
| `part-27-instrument-button-two.jpg` | 楽器アイコンの3項目。Insert New Instrument だけ選択可能 | UIF-05 |
| `part-29-band-created.jpg` | Insert New Instrument 後。Bands 行と第1小節の Band0 が増えた | UIF-05 |
| `part-30-instrument-menu-after.jpg` | 第2パートで開き直した楽器メニュー。Open Band Editor と Locate Band は灰色 | UIF-05 |
| `part-40-open-band0.jpg` | Band0 の初期画面。PCh# 1 と Piano 1、格子上のマーカー1 | UIF-05 |
| `part-41-band-instrument-menu.jpg` | Band0 の PChannel 行を右クリックしたメニュー | UIF-05 |
| `part-43-band-instrument-picker.jpg` | PChannel(s) Properties。Instrument、Vol、Pan とスピン欄 | UIF-05 |
| `part-44-band-patch-menu.jpg` | 楽器ボタンのカテゴリと Other DLS | UIF-05 |
| `part-45-band-piano-menu.jpg` | Piano の階層。GS と8音色 | UIF-05 |
| `part-46-band-gs-menu.jpg` | GS のピアノ音色バリエーション | UIF-05 |
| `part-49-escape-patch-menu.jpg` | Esc で階層を閉じた後。プロパティに Piano 1 と GM (0, 0, 0) | UIF-05 |
