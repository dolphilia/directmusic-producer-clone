# SEG-14　Variation Choices の Ctrl・Shift と選択範囲

[調査計画](README.md) · [通常クリック・ドラッグの対照](seg-14-variation-choice-cells.md) · [入力と実行ファイル](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/fixture.json) · [選択範囲の測定](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/selection.json) · [保存値の照合](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/save-measurements.json)

2026-11-16（日本時間）、Windows 11 25H2（26200.9974、96 DPI）、DirectMusic Producer 5.3.0.900 を使用。画面は **1166×352 px**。スクリーンキーボードの下へ移動して撮影した。青い光と太い矢印は操作ツールの表示。View は Project Tree、Standard Toolbar、Status Bar、Transport Controls の4項目。

## 操作とキー状態の検証方法

**SegmentPattern** の Pattern Part にある音符と疑問符のボタンから **Variation Choices** を開いた。行1〜4は全条件がオン、行5〜32は網掛けで無効。行ボタンは左端の番号の隣。画像左上を原点とし、行ボタン x=218、Functions の **I** x=235、**V** x=477、Root の **b** x=708。行中心は y=138から18 px刻み。

Computer Use の Windows 用 API で実キーとクリックを同時に送る指定がないため、実キーボードでの操作は追試に残る。調査用コピーでは行ボタンと条件セルの左ボタン押下を処理する箇所に限り、**GetAsyncKeyState** の戻り値をクリックごとの表から供給した。Ctrl は 0x11、Shift は 0x10。押下状態は戻り値の最上位ビットで渡す。原版の各ハンドラーはその戻り値を受け取って選択と保存を実行した。行12件・セル10件のカウンターと、実際に読み込んだコンポーネントのパスを確認した。 [GetAsyncKeyState](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getasynckeystate) · [仮想キーコード](https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes) · [比較用コピーの作成](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/prepare_key_probe.py) · [行操作後のカウンター](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/captures/13-row-input-counts.json) · [セル操作後のカウンター](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/captures/17-cell-input-counts.json)

最初の起動が読み込んだインストール先の OCX では、通常クリックで行1の赤が行3へ移った。検証用 EXE にマニフェストを追加し、Style Designer と Variation Choices の ActiveX コントロールを作業フォルダーの OCX から読み込ませた。 [対照の読込先](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/captures/03-installed-component.json) · [試験プロセスのマニフェスト](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/producer-probe.manifest) · [元のクリック処理](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/original-click-handlers.txt)

![Pattern Part の音符と疑問符から Variation Choices を開く](figures/var-key-01-rows-editor-observed-0.jpg)

![インストール先の OCX で行1を通常クリック](figures/var-key-02-r01-0.jpg)

![続けて行3を普通に押すと赤い選択が行3へ移る](figures/var-key-03-r02-0.jpg)

![検証用 OCX で開いた直後。行1〜4は有効、行5以降は網掛け](figures/var-key-04-12-rows-ready-0.jpg)

## 行ボタン

通常クリックで単一行を選び直すと、その行が Shift 選択の基点になる。**Ctrl** は対象行の選択を反転し、離れた行を組み合わせられる。**Shift** は基点と押した行を含む連続範囲へ選択を置き換える。下へ広げた後に上側を押しても、通常クリックで選んだ行2が基点だった。**Ctrl+Shift** は今回の条件で Ctrl の選択反転になった。無効行も赤く選択でき、行4から7の範囲に網掛けの行5〜7が含まれた。原版の保存では条件値と無効ビットが入力と一致した。

| 操作 | 押下状態と行 | 赤い行 |
| --- | --- | --- |
| R01 | 通常・行1 | 1 |
| R02 | Ctrl・行3 | 1、3 |
| R03 | Ctrl・行1 | 3 |
| R04 | Ctrl・行3 | なし |
| R05 | 通常・行2 | 2 |
| R06 | Shift・行4 | 2、3、4 |
| R07 | Shift・行1 | 1、2 |
| R08 | Ctrl+Shift・行4 | 1、2、4 |
| R09 | 通常・行7 | 7 |
| R10 | Shift・行4 | 4、5、6、7 |
| R11 | 通常・行5 | 5 |
| R12 | Ctrl・行5 | なし |

![R01。通常・行1。赤い行は 1](figures/var-key-05-live-r01-0.jpg)

![R02。Ctrl・行3。赤い行は 1、3](figures/var-key-06-live-r02-0.jpg)

![R03。Ctrl・行1。赤い行は 3](figures/var-key-07-live-r03-0.jpg)

![R04。Ctrl・行3。赤い行は なし](figures/var-key-08-live-r04-0.jpg)

![R05。通常・行2。赤い行は 2](figures/var-key-09-live-r05-0.jpg)

![R06。Shift・行4。赤い行は 2、3、4](figures/var-key-10-live-r06-0.jpg)

![R07。Shift・行1。赤い行は 1、2](figures/var-key-11-live-r07-0.jpg)

![R08。Ctrl+Shift・行4。赤い行は 1、2、4](figures/var-key-12-live-r08-0.jpg)

![R09。通常・行7。赤い行は 7](figures/var-key-13-live-r09-0.jpg)

![R10。Shift・行4。赤い行は 4、5、6、7](figures/var-key-14-live-r10-0.jpg)

![R11。通常・行5。赤い行は 5](figures/var-key-15-live-r11-0.jpg)

![R12。Ctrl・行5。赤い行は なし](figures/var-key-16-live-r12-0.jpg)

## 条件セル

通常クリックは対象条件のオン・オフを切り替える。**Ctrl** では押したセルが赤く選択され、別のセルへ追加できる。同じセルをもう一度 Ctrl で押すとそのセルだけが選択から外れ、Shift の基点は直近に Ctrl で押したセルになる。**Shift** では開始と終端の行・列を含む矩形が赤くなる。範囲を選び直すと前の矩形が置き換わった。**Ctrl+Shift** では押したセルだけが矩形に追加された。選択が Functions から Root をまたぐ例と、網掛けの無効行に及ぶ例も採取した。

セルの矩形が赤いときに右クリックを開いた例では **Copy Row(s)** と **Paste Row(s)** が灰色。セルの矩形を選んだ後の保存は、条件 I を通常クリックした直後と全バイト一致した。

| 操作 | 押下状態とセル | 結果 |
| --- | --- | --- |
| C01 | 通常・行1の I | 行1の I をオフ |
| C02 | Ctrl・行1の I | 行1の I が赤い |
| C03 | Ctrl・行3の V | 行1の I と行3の V が赤い |
| C04 | Ctrl・行3の V | 行3の V の赤が消える |
| C05 | Shift・行1の I | 行1〜3の I〜V |
| C06 | Shift・行4の I | 行3〜4の I〜V |
| C07 | Ctrl+Shift・行2の I | 前の矩形に行2の I を追加 |
| C08 | Ctrl・行6の b | さらに無効行6の b を選択 |
| C09 | Shift・行4の V | 行4〜6の V〜b |
| C10 | 通常・行6の b | 行6は b のみオン。赤い選択を解除 |

![C01。通常・行1の I。行1の I をオフ](figures/var-key-17-live-c01-0.jpg)

![C02。Ctrl・行1の I。行1の I が赤い](figures/var-key-18-live-c02-0.jpg)

![C03。Ctrl・行3の V。行1の I と行3の V が赤い](figures/var-key-19-live-c03-0.jpg)

![C04。Ctrl・行3の V。行3の V の赤が消える](figures/var-key-20-live-c04-0.jpg)

![C05。Shift・行1の I。行1〜3の I〜V](figures/var-key-21-live-c05-0.jpg)

![C06。Shift・行4の I。行3〜4の I〜V](figures/var-key-22-live-c06-0.jpg)

![C07。Ctrl+Shift・行2の I。前の矩形に行2の I を追加](figures/var-key-23-live-c07-0.jpg)

![C08。Ctrl・行6の b。さらに無効行6の b を選択](figures/var-key-24-live-c08-0.jpg)

![C09。Shift・行4の V。行4〜6の V〜b](figures/var-key-25-live-c09-0.jpg)

![C10。通常・行6の b。行6は b のみオン。赤い選択を解除](figures/var-key-26-live-c10-0.jpg)

![C05 の矩形選択中。Copy Row(s) と Paste Row(s) は灰色](figures/var-key-27-16-cells-context-observed-1.jpg)

## 保存と再読込

条件セルがオフの場合は文字が灰色になり、選択だけの場合はそのセルの背景が赤くなる。最後に行6の b を通常クリックすると、網掛けがなくなり b だけが黒くなった。Project を閉じて開き直すと、行1の I オフと行6の b オンが表示された。再読込した SGP は閉じる前の保存と全バイト一致。ノート・CC・表示 Variation は5点の保存・再読込で同じだった。

| 保存ファイル | 選択操作または変更 | 初期状態と異なる条件値 | 無効ビット |
| --- | --- | --- | --- |
| [S00-rows](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/saved/S00-rows.sgp) | 行ボタン12操作の後 | なし | 0xFFFFFFF0 |
| [S01-normal-I](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/saved/S01-normal-I.sgp) | 行1の I を通常クリック | 行1 0x7FFFFFFE | 0xFFFFFFF0 |
| [S02-key-selection](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/saved/S02-key-selection.sgp) | Ctrl・Shift のセル選択を終えた後 | 行1 0x7FFFFFFE | 0xFFFFFFF0 |
| [S03-normal-b](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/saved/S03-normal-b.sgp) | 行6の b を通常クリック | 行1 0x7FFFFFFE、行6 0x20400000 | 0xFFFFFFD0 |
| [S04-reopened](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/saved/S04-reopened.sgp) | Project 再読込 | 行1 0x7FFFFFFE、行6 0x20400000 | 0xFFFFFFD0 |

![S01。通常クリックで行1の I が灰色](figures/var-key-28-s01-normal-i-saved-0.jpg)

![S02。セル選択を画面に残したまま保存](figures/var-key-29-s02-key-selection-saved-0.jpg)

![S03。行6の b だけ黒。赤い選択は消える](figures/var-key-30-s03-normal-b-saved-0.jpg)

![Project 再読込後。行1の I と行6の b の設定を復元](figures/var-key-31-18-reopened-choices-0.jpg)

## 終了時の状態

検証用コピーを終了してから、開始時に使っていた原版コピーを起動した。Project を閉じた Producer 1件で、View は調査用の4項目。採取中は x50% のまま操作した。 [終了時のウィンドウ](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/captures/final-windows.json) · [開始時・終了時の実行ファイル](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/processes.json)

掲載画面 33 枚。 [画面と採取元](../../../work/original-gui/SEG-14-variation-choices-key-click/20261115T154520657933Z/published-figures.json)

![原版コピーを開き直した後の View。調査用4項目](figures/var-key-32-90-final-view-1.jpg)

![Project を閉じた原版コピー1件。x50%](figures/var-key-33-91-final-idle-0.jpg)
