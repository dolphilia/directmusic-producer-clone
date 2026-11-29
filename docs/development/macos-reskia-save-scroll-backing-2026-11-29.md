# 保存パネル・Track Groupのスクロール・バッキング倍率

基準候補は、ZIPから展開して署名とハッシュを確認したarm64 Release。実行ファイルSHA-256は `3760b240a7f47de1bf5d3e0a4788453194e8a8b7a4c512022eb1b4ec6e824874`。Velocity Gainを追加済みの `Param Proof.pro` を各試行に複製し、英語1280 ptのAppKit窓で比較した。保存パネルとスクロールの比較では共通部品・エディターのReskiaを有効にし、`PRODUCER_APPKIT_RESKIA_FRAME=0/1` で最終提示を切り替えた。候補と入力のハッシュ、手順と結果は外部ディスクの `scratch/reskia-save-scroll.TpcWxq/` に保存した。[前回の候補と入力](macos-reskia-embedded-choice-2026-11-29.md)

## macOSの保存パネル

Command＋Option＋Sで「Save Segment As」を開いた。保存パネルの位置と寸法は両方式とも `745,222,430,195` pt。名前を入力してEscで閉じるとVelocity Arrangementへ戻り、Project Treeがフォーカスを受け、入力一式が全バイト一致した。再度開いて `Saved Panel Copy.sgp` を確定すると、メイン窓に戻り、元のSegmentが開いたままTreeに新しい行が追加された。元のSegmentとDLSは入力と一致し、両方式の出力SGPは元Segmentと全バイト一致した。SHA-256は `90674b1cdedf02d7c886448e555459634ad084a56af6bfc95be51e7409828f24`。Projectの両保存物で異なるのは、追加参照の `filh` にある生成ファイルIDとファイル時刻だった。[Save Asの実装](../../apps/desktop/src/Main.cpp#L12479) · [Projectのファイル参照](../../modules/formats/src/project.cpp#L241)

別プロセスで保存後のProjectを開き、Treeから新しいファイルを開いてParameter Control Track Propertiesへ移動できた。両方式とも再起動後にコピーを開いて終了すると保存確認が出たため、Noで閉じ、ディスク上のコピーが確定時と一致することを確認した。証拠は `live/save-{0,1}/{edit,reopened}/`、`save-copies.sha256`、`save-project-compare.txt`。

## 短い間隔のTrack Groupスクロール

32件のTrack Group一覧を開き直し、選択されたGroup 1と先頭位置を確認してから、同じ位置にピクセルスクロールを送った。比較の順をCoreGraphics→Reskia、Reskia→CoreGraphicsと逆転し、各方式で4条件を2回ずつ実行した。12入力・21／42 ms間隔では108 pt、34入力・42／85 ms間隔では一覧の下端264 ptで揃い、どちらの順でも同じ行・位置になった。前回42 ms間隔で一度出た到達位置の差は再現しなかった。各試行のEscでGroup 1を保持し、Projectは入力と全バイト一致した。Reskiaの98×176 pxの部分ラスタは各84件で、p95は0.371 msと0.382 ms。入力時刻、表示行と座標は `rapid-results.txt` と `live/rapid-{0,1}-{a,b}/` にある。[前回のスクロール比較](macos-reskia-embedded-choice-2026-11-29.md#track-groupの32件の一覧)

## 浮動Propertiesの倍率変更

基準候補のParameter Control Track Propertiesを開き、実機の論理寸法1920×1080 ptを保って2倍→等倍→2倍に切り替えた。AX座標は保持されたが、切替直後のログに浮動Propertiesの全域ラスタが出なかった。等倍で一覧を操作してから2倍に戻した場合、本文の比較領域261,800画素のうち5,482画素が変わり、前の倍率で描いた領域が拡大された。試験後に実機を元のモードに復元した。証拠は `live/scale-baseline/`。

ReskiaのAppKitバッキングを選ぶ時点で、ネイティブビューごとにバッキング変更を登録するようにした。通知を受けると対応するJUCEコンポーネントを再描画する。登録はビューの破棄時に解除する。メイン窓とHelpで個別に保持していた監視も同じ仕組みに揃えた。[バッキングの選択](../../apps/desktop/src/appearance/AppKitWindow_mac.mm#L72) · [通知と登録の解除](../../apps/desktop/src/appearance/WindowBackingRepaint_mac.mm#L7)

更新候補は通常・Reskia構成のarm64 Releaseで各159件のCTestに合格した。署名を確認しZIPを別ディレクトリに展開した実行ファイルのSHA-256は `4f03a622492cb347e86be6f8586fd212f7f3030c7f00f247045192e34c51e91d`。以下は倍率を切り替えてから次の入力を送る前に確認したReskiaの全域ラスタ。AXの論理寸法はすべての切替で保持された。

| 画面 | 等倍 | 2倍へ復帰 |
| --- | ---: | ---: |
| 浮動Properties | 391×172 px | 782×344 px |
| AppKitの子文書 | 1,096×699 px | 2,192×1,398 px |
| メイン窓 | 1,280×800 px | 2,560×1,600 px |
| Help | 740×480 px | 1,480×960 px |

浮動Propertiesは内側の255,640画素が往復前後で一致した。上端の1画素行に、最大6のRGB各成分の差が残った。Helpの比較領域1,258,400画素は全数一致した。等倍でTrack Groupを開いてEscで閉じられた。別の試行で新しい候補の描画面を一時的に失敗させ、同じ起動でReskiaへ復帰してVelocity Gainの追加・保存、別起動まで再確認した。メトロノームの独立一覧はEsc・選択・別起動のB 1、Save Asは取消し・確定と別起動後のコピーを修正済み候補でも比較した。証拠は `scale-results.txt`、`recovery-events.txt`、`live/scale-candidate/`、`live/help-scale/`、`live/surface-recovery/`、`live/choice-recheck/`、`live/save-recheck/`。倍率の異なる物理ディスプレイ間の移動は引き続き照合する。
