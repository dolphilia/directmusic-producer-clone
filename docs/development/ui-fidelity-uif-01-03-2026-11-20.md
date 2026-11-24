# UIF-01-03　2つの子窓の上下・左右・重ね整列

2文書の整列と、整列直後のTimelineへのキー入力を修正して受け入れた。1280／900 ptの両方で、Windowメニューの3操作をクリックと矢印＋Returnで照合した。アクティブ文書と各横位置を保ち、Ctrl+EとCtrl+GはアクティブなTimelineだけに届いた。Save Project後のPROと2 SGPは全バイト一致した。Release CTestは148件成功した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-01-03/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-01-03/ctest.log)

## 原版と比較条件

O。DirectMusic Producer 5.3.0.900のSEG-02の本文と11図を順に確認した。親は最大化、撮影条件はWindows 11、1280×800、96 DPI。全体の掲載画像は1280×752 px。図02ではCascade、Tile Horizontally、Tile Verticallyの順で、Segment1にチェックがある。図03はSegment1が上、図05は左、図07はSegment2の右下で前面に重なる。横位置の基準はSegment1の第11小節とSegment2の第1小節。本文と全11図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` に一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md) · [原版の上下整列](../../legacy/windows/docs/analysis/original-gui/figures/mdi-03-tile-horizontally.jpg) · [原版の左右整列](../../legacy/windows/docs/analysis/original-gui/figures/mdi-05-tile-vertically.jpg) · [原版の重ね整列](../../legacy/windows/docs/analysis/original-gui/figures/mdi-07-cascade.jpg) · [全資料のSHA-256](../../local/evidence/ui-fidelity/UIF-01-03/original.sha256)

L。原版の作業入力はcheckoutにないため、UIF-01-02の合成 `Toolbar Comparison.pro` とSegment1／2を複製した。両段階でmacOS 15.6.1 arm64、1280×828／900×828 pt、Retina 2倍、ツールバー9段、Tree 184 pt。Segment1のPChannel 10を展開し、左端を30,720 tick、Segment2を0 tickに設定した。両窓を開き、Segment1をアクティブかつ最大化した状態を整列の入口とした。[比較入力のSHA-256](../../local/evidence/ui-fidelity/UIF-01-03/fixed-wide/input.sha256) · [初期表示設定](../../local/evidence/ui-fidelity/UIF-01-03/fixed-wide/initial.settings) · [整列前の画面](../../local/evidence/ui-fidelity/UIF-01-03/fixed-wide/before.jpg)

## フォーカスの修正と整列

旧候補UIF-09-08でも3種の配置と横位置は保たれた。最大化中にCtrl+EでSnapがNoneになることを確認し、Gridに戻してから、1280 ptでは上下整列をクリック、900 ptでは左右整列をキーで実行した。子窓が通常サイズになるとフォーカスはTreeのSegment1へ移り、同じCtrl+Eを押してもSnapはGridのままだった。既存のエディターフォーカス復帰を3整列コマンドに接続し、Propertiesの対象を選び直す処理は呼ばないようにした。[最大化中のキー入力](../../local/evidence/ui-fidelity/UIF-01-03/wide/maximised-snap-control.txt) · [1280 ptの修正前](../../local/evidence/ui-fidelity/UIF-01-03/wide/horizontal-from-focused-max.txt) · [900 ptの修正前](../../local/evidence/ui-fidelity/UIF-01-03/narrow/vertical-from-focused-max.txt) · [ソース差分](../../local/evidence/ui-fidelity/UIF-01-03/source-delta.patch)

修正後は2つの幅と2つの入力方法の全組合せで、最大化した状態から3種の整列を確認した。親タイトルとPrimaryはSegment1を保ち、子タイトルバーが現れ、Treeとツールバーの位置は維持された。2窓の左端は30,720／0 tickで、見える小節数は幅に応じて変わった。配置直後のCtrl+EでSegment1だけがNoneになり、Ctrl+GでGridへ戻った。Windowを開いてEscで閉じた場合は最大化、Primaryと横位置を維持した。キーボード試験では矢印で明示選択してから確定した。メニューを開いた直後のReturnだけではCascadeが確定しない試行があった。[1280 ptの上下整列](../../local/evidence/ui-fidelity/UIF-01-03/fixed-wide/horizontal.jpg) · [900 ptの左右整列](../../local/evidence/ui-fidelity/UIF-01-03/fixed-narrow/vertical.jpg) · [900 ptのCascade選択](../../local/evidence/ui-fidelity/UIF-01-03/fixed-narrow/cascade-menu.txt) · [1280 ptのキー確定後](../../local/evidence/ui-fidelity/UIF-01-03/fixed-narrow/wide-key-cascade-snap.txt)

| 操作 | 配置と実測 |
| --- | --- |
| Tile Horizontally | Segment1が上、Segment2が下。作業領域を等分し、各窓の幅は1280／900 ptで1,096／716 pt。狭い高さではピアノロールの一部が隠れる。 |
| Tile Vertically | Segment1が左、Segment2が右。各窓の幅は548／358 pt。2窓とも上端は同じで、Segment1の青いタイトルと第11小節を保持。 |
| Cascade | Segment2が背後、Segment1が右下の前面。前面の幅は1,006／626 pt。背後からのずれはMac 18 pt、掲載図07で約26 px。非アクティブのタイトル色、メニュー内のArrange Icons、原版の重なり寸法との差は引き継ぐ。 |

1280 ptでSegment2をアクティブにしてツールバーのCascadeも実行した。今度はSegment2が前面とPrimaryを取り、Ctrl+Eは左端0 tickのSegment2のみに届いた。旧・修正候補の4プロセスで、Save Project後も各3ファイルのバイトと2 SGPの更新時刻を保持した。PROは更新時刻のみ変わった。待機中のCore Audio callbackを確認し、演奏開始と非ゼロ出力は0。固定JUCEのarm64 Releaseを構成・署名し、ZIPから展開した5ファイルの内容とモードを照合した。旧候補とのビルド入力229ファイルの差はMain.cppの1件で、4プロセスは終了コード0。[Segment2の対照](../../local/evidence/ui-fidelity/UIF-01-03/fixed-wide/toolbar-active-second.txt) · [保存後の寸法・更新時刻](../../local/evidence/ui-fidelity/UIF-01-03/fixed-wide/input-after-stat.txt) · [修正候補のSHA-256](../../local/evidence/ui-fidelity/UIF-01-03/candidate.sha256) · [展開照合](../../local/evidence/ui-fidelity/UIF-01-03/bundle-match.txt)

## 原版画像の記録

| 画像ID | Oで確認した状態と引継ぎ |
| --- | --- |
| `mdi-02-window-menu.jpg` | 3整列の順序とSegment1のチェック。今回照合。 |
| `mdi-03-tile-horizontally.jpg` | Segment1が上でアクティブ。第11小節とピアノロール下部の切れ。今回照合。 |
| `mdi-05-tile-vertically.jpg` | Segment1が左。左右の第11／1小節とCC行。今回照合。 |
| `mdi-07-cascade.jpg` | Segment1が右下の前面、背後のタイトル文字と操作ボタンは淡色。今回照合。 |
| `mdi-08-moved.jpg` | タイトルバーを動かすと右下へ移動し、背後のTimeSig・Bandsが見える。UIF-01-04。 |
| `mdi-11-bottom-edge-resize.jpg` | 下辺が上がり、高さと表示鍵域が減る。UIF-01-04。 |
| `mdi-12-right-edge-resize.jpg` | 右辺が左へ寄り、第11小節を維持しつつ右端の小節が減る。UIF-01-04。 |
| `mdi-13-corner-grow.jpg` | 右下角から幅・高さが同時に増える。UIF-01-04。 |
| `mdi-14-minimized.jpg` | 左下に小枠が残り、親タイトルとTransportはSegment2。最小化の後続ケース。 |
| `mdi-15-restored.jpg` | Segment1が元の位置・寸法と第11小節に戻る。復元の後続ケース。 |
| `mdi-16-child-maximized.jpg` | 子の操作ボタンが親のメニュー行に移り、Treeを保持。最大化の後続ケース。 |

次はUIF-01-04で子窓の移動・下辺・右辺・右下角を照合する。押下中のポインターや上辺・左辺の原版資料は追試条件として残す。[原版の移動とサイズ変更](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md#手動で移動サイズ変更)
