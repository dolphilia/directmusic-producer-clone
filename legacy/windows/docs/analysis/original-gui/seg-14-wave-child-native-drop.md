# SEG-14 Wave Track の Project Tree 子ノードからの通常ドロップ

2026-11-16。DirectMusic Producer 5.3.0.900 の無改変コピーで、展開した **SfxCow** 子ノードのアイコンを Wave Track の空きへドラッグした。**Variation 1・2** を表示した試行で、押下中にコピー形状が出て、解放後に SfxCow の波形が追加された。保存は前回の **SfxCow.wvp** ファイル行からの成功例とバイト単位で一致した。画面とカーソル画像を合わせて16点掲載する。 [前回の追跡とファイル行からの成功例](seg-14-wave-tree-drop-routing.md) · [子ノードから追加した SGP](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/saved/CleanChild-02.sgp) · [保存が一致した前回の SGP](../../../work/original-gui/SEG-14-wave-tree-drop-routing/20261115T231139758Z/saved/N-FileBoth.sgp)

## 起点とドロップ先

1. Project の **Segment1.sgp** を開く。4/4 の7小節。上段の PChannel 1 は、レイヤー a の第4・6小節とレイヤー b の第2小節に SfxAlarm がある。レイヤー a の第1小節は空。上段の **1・2** を表示する。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls。親ウィンドウは1166 × 352 px、試聴速度の表示は **x50%**。
2. Project Tree の **SfxCow.wvp** をダブルクリックすると Wave エディターが開き、下に **SfxCow** 子ノードが現れる。**Ctrl+Tab** で Segment1 に戻ると、タイムラインを手前に表示した状態で子ノードが見える。
3. 成立した試行 **CleanChild-02** では、Tree の Segment1 子ノードのアイコンを先にクリックし、Wave の起点は選択していない。フォーカスがツリーにあることを確認した後、**SfxCow のアイコン (69, 302)** から **レイヤー a の第1小節の空き (309, 219)** へ左ドラッグ。座標は親ウィンドウの画面左上からの px。対照のファイルアイコンは **(52, 286)** で、解放点は共通。スクロール位置が異なる初回のファイル行対照は **(98, 270)** を使った。 [素材、実行ファイルと試行条件](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/fixture.json) · [成功を含む試行の操作時刻](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/captures/CleanChild-index.json)

![SfxCow.wvp を開き、Wave エディターと Project Tree の SfxCow 子ノードを表示](figures/wave-child-native-open-wave.jpg)
![Ctrl+Tab で Segment1 に戻る。子ノードを展開したまま、レイヤー a の第1小節は空](figures/wave-child-native-return.jpg)
![成立した試行の直前。Segment1 の子ノードを選択し、SfxCow の名前編集欄は閉じている](figures/wave-child-native-source.jpg)

## 押下中と解放後

成功した試行では、起点に矢印、解放先に矢印を採取し、解放前に **右下に四角とプラスの付いたコピー形状**へ変わった。解放先で左ボタンが押されていた最初と最後のサンプル間は **15.362 ms**。その区間に矢印9サンプルとコピー形状4サンプル。解放後はコピー形状と Wait が短く出て、通常の矢印に戻った。大きい黒い矢印と青い光は画面操作ツールの位置表示。32 × 32 px のカーソル図は OS から別に採取した。 [カーソルとボタン状態の記録](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-CleanChild/samples.csv) · [カーソルのハンドルと画像の対応](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-CleanChild/cursors.csv)

解放後、SfxCow のラベルと波形が**赤い選択状態**でレイヤー a に現れ、元の3つの SfxAlarm はそのまま。Transport と Tree の選択は Segment1。波形を選んで **Wave Properties** を表示すると参照は **FarmGameProject: SfxCow**。開始は **1:2:4:0**、終了は **2:1:4:−79**。**Variations** タブに **1・2** のチェックがある。SGP では物理開始 **1344 clocks**、論理開始 **768 clocks**、長さ **2225 clocks**、レイヤー **0**、所属マスク **3**。

![解放後。レイヤー a に赤い SfxCow。元の3つの SfxAlarm は青い](figures/wave-child-native-added.jpg)
![成功したドラッグで左ボタン押下中に採取した、矢印とプラスのコピー形状](figures/wave-child-native-cursor-copy.png)
![Wave Properties。参照は FarmGameProject: SfxCow。Start と End の保存値を表示](figures/wave-child-native-wave-props.jpg)
![Variations タブの1と2にチェック](figures/wave-child-native-variations.jpg)

Project を閉じて開き直すと、波形は青色で同じ場所に表示された。番号 **1** と **2** をそれぞれダブルクリックして単独表示した。SfxCow は両方の画面に残り、SfxAlarm は所属先に応じて表示が変わった。表示切替を破棄して閉じた後も、作業中の SGP と成功直後に採取した SGP のハッシュは一致した。 [保存と再読込の照合](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/measurements.json)

![同じ Project を開き直すと、追加済みの SfxCow が青い波形で表示される](figures/wave-child-native-reopened.jpg)
![Variation 1 の単独表示。SfxCow と第4小節の Alarm が表示される](figures/wave-child-native-one.jpg)
![Variation 2 の単独表示。SfxCow と第2・6小節の Alarm が表示される](figures/wave-child-native-two.jpg)

## 対照と再試行

表のカーソル回数と押下サンプル間は、解放先で左ボタンが押されていた時間だけを集計した。追加件数は各回に採取した SGP の Wave 項目を照合した値。全33件で Variations の表示マスクは3。

| 起点・条件 | 試行数 | 追加が成立 | 解放先の押下サンプル | 各試行の押下サンプル間（ms） | 記録 |
| --- | ---: | ---: | --- | ---: | --- |
| ファイル行の名前付近 | 1 | 0 | 矢印 17 | 16.0〜16.0 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-N-FileBoth/samples.csv) |
| 子ノード名を選択後にドラッグ | 8 | 0 | 矢印 15、I ビーム 108 | 14.6〜16.3 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-ChildRepeat/samples.csv) |
| 子ノードのアイコン | 5 | 0 | 矢印 72 | 15.6〜16.5 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-ChildIcon/samples.csv) |
| ファイル行のアイコン | 5 | 0 | 矢印 77 | 15.2〜19.2 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-FileIcon/samples.csv) |
| 子ノードのアイコン、AboveNormal | 4 | 0 | 矢印 56 | 15.0〜17.4 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-ChildPriority/samples.csv) |
| ファイル行のアイコン、AboveNormal | 4 | 0 | 矢印 63 | 15.3〜16.4 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-FilePriority/samples.csv) |
| ツリーにフォーカスがある子ノードの試行 | 2 | 1 | 矢印 24、コピー形状 4 | 15.4〜15.8 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-CleanChild/samples.csv) |
| ツリーにフォーカスがあるファイル行の対照 | 2 | 0 | 矢印 29 | 15.3〜15.8 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-CleanFile/samples.csv) |
| 別の Project での子ノードの追試 | 2 | 0 | 矢印 30 | 15.4〜15.7 | [CSV](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-CleanChildAgain/samples.csv) |

選択済みの子ノード名を再度クリックした条件では、8件のうち6件で、ドラッグ前にツリーの **SfxCow** 編集欄にフォーカスがあることを採取した。解放先でも押下中に **I ビーム**が現れた。**Esc** で名前編集を取り消した。その後の追試では別ノードのアイコンを先に選び、フォーカスがツリーであることを再確認した。

フォーカスを確認した **子ノード4試行のうち1件**で追加が成立した。ファイル行の試行は今回すべて追加なし。前回の通常操作ではファイル行でコピー形状と追加を観測済み。同じ起点・解放先でも発生した結果に差があり、成立に必要な押下時間は特定できていない。AboveNormal は比較用のプロセスだけに設定し、同じ押下の範囲では追加に至らなかった。 [前回の通常操作](seg-14-wave-tree-drop-routing.md) · [押下時間と各保存の照合](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/audit_child_drop.py)

![選択済みの子ノード名を再度クリック。SfxCow の名前編集欄が開いた](figures/wave-child-native-name-edit.jpg)
![子ノード名に対する押下中に採取した I ビーム](figures/wave-child-native-cursor-text.png)
![ファイル行のアイコンから同じ位置へ。解放後、レイヤー a の第1小節は空](figures/wave-child-native-file-no-add.jpg)
![別の Project コピーで子ノードを同じ位置へ。解放後、レイヤー a の第1小節は空](figures/wave-child-native-child-no-add.jpg)

## 一時設定と復帰

押下と移動を分けるため Windows のマウスキーと Ctrl による加速を一時的に有効にした。空の作業領域でテンキー操作を送り、カーソル位置と左ボタン状態を追跡した。この試行では、位置の変化と押下をいずれも検出できなかった。マウスキーは無効に戻し、速度、加速、NumLock の値を開始時と照合した。最高速度は Windows の設定 API を使って元の値に戻した。 [テンキー入力の確認記録](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/tools/cursor-MouseKeysPilot/samples.csv) · [復元した Windows 設定](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/settings/mouse-keys-restored.json) · [Windows の設定 API](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-systemparametersinfow)

検証用コピーの優先度を **Normal** に戻してから閉じた。元の原版コピーを1件だけ起動し、Project を閉じ、x50% と View の調査用4項目を確認した。 [画像の出典、寸法とハッシュ](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/published-figures.json) · [復帰時のプロセス記録](../../../work/original-gui/SEG-14-wave-child-native-drop/20261116T005512440Z/captures/99-original-processes.json)

![Windows のマウスキー設定。作業前は無効](figures/wave-child-native-keys-before.jpg)
![元の原版コピーの View で調査用の4項目を確認](figures/wave-child-native-view.jpg)
