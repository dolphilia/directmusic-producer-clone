# UIF-08-17　StylePlayerの窓の移動と固定寸法

macOS Releaseの1280／900 ptで、タイトル周辺からの移動、右端ドラッグ後の固定寸法、閉鎖後の編集への復帰を修正して受入。900 ptでは画面下端まで動かした後の操作も照合した。原版StylePlayerの掲載実機図は54/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-17/verification.json)

## 原版資料と比較条件

O。図88・89は20th C. Chorale／classical colors／Default、Risingの24小節、Intro／Endオンで試聴停止中。タイトルをドラッグすると原版の左上が (517, 157) から (580, 199) へ移動した。右端を内側へドラッグした図89も247×437 px、96 DPI。原版はタイトルの閉じるボタンとAlt+F4で終了できた。図と本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の移動・終了の記録](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#about移動終了素材なしの起動) · [2図の一覧](../../local/evidence/ui-fidelity/UIF-08-17/reference/overview.png)

L・D。UIF-08-14で確認した保存済みProjectを複製した。C Signal／Harmony Signal、Rising、24小節、Intro／Endオン、Seed 654。比較用StyleはMotifなし。macOS 15.6.1、Retina 2×で本体は2560×1656／1800×1656 px、StylePlayerは両幅で1140×1142 px（570×571 pt）。1280 ptではTree、900 ptではファイル選択から同名のSegmentを開いた。既存の `--monitor-probe` にStylePlayerが表示されている間の画面上の論理座標を加え、スクリーンショットと突き合わせた。[比較用Projectの準備](../../local/evidence/ui-fidelity/UIF-08-17/setup.py) · [位置の計測](../../apps/desktop/src/Main.cpp#L1920)

## ドラッグの範囲と寸法

I・L。計測を加えた基準版では、タイトルに右63 pt・下42 ptのドラッグを入力した試行で位置が指定の差分に追従せず、右端に左50 ptのドラッグを入力した試行でも窓全体が動いた。寸法はどちらも固定だった。修正版はタイトル周辺36 ptに移動を限定し、マウスイベントの画面座標から位置を求める。移動先は画面の作業領域に収め、右端での操作では位置と寸法を維持する。[基準版のタイトルドラッグ](../../local/evidence/ui-fidelity/UIF-08-17/wide-baseline-title-drag-gesture.json) · [基準版の右端ドラッグ](../../local/evidence/ui-fidelity/UIF-08-17/wide-baseline-edge-drag-gesture.json) · [修正箇所](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L205)

L。両幅で同じ右63 pt・下42 ptのジェスチャーを行い、実測も右63 pt・下42 pt。右端から内側へ50 ptのドラッグでは位置が変わらなかった。

| 本体の幅 | タイトルドラッグ前の左上 | タイトルドラッグ後と右端ドラッグ後の左上 | 両操作後の寸法 |
| --- | --- | --- | --- |
| 1280 pt | (675, 230) pt | (738, 272) pt | 570×571 pt |
| 900 pt | (485, 230) pt | (548, 272) pt | 570×571 pt |

L。900 ptではさらにタイトルを右200 pt・下522 ptドラッグした。実際は下162 ptで止まり、左上 (748, 434) pt、寸法570×571 ptで下部のボタンまで操作できた。両幅ともドラッグ前のSeed 2026とフォーカスを保持し、欄を選び直さず2027へ入力した。[900 ptのタイトルドラッグ](../../local/evidence/ui-fidelity/UIF-08-17/narrow-title-drag-gesture.json) · [900 ptの画面下端までのドラッグ](../../local/evidence/ui-fidelity/UIF-08-17/narrow-desktop-limit-gesture.json) · [移動後の入力とメニュー](../../local/evidence/ui-fidelity/UIF-08-17/narrow-comparison.jpg)

## 閉じた後の状態

L。移動先でPlay Previewを押すと48 kHz／256フレームのCore Audio callbackでDLSが発音した。StylePlayer MenuのClose StylePlayerで試聴が停止し、Relative Style ArrangementのPrimary、編集カーソル、横スクロールを保持して復帰した。再度開くと元の位置とSeed 654、進捗0を確認し、Escapeでも同じSegmentへ戻った。両幅で通常終了後の各8ファイルのSHA-256と更新時刻が一致した。Debug／Releaseの構成とビルド、CTest各147件が成功した。[閉鎖後の画面](../../local/evidence/ui-fidelity/UIF-08-17/narrow-closed.jpg) · [保存物と計測の照合コード](../../local/evidence/ui-fidelity/UIF-08-17/verify.py) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-17/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-17/ctest-release.log)

## 残差と次のケース

Macは本体に関連付けたモーダルで、タイトル周辺のドラッグとメニュー／Escapeでの閉鎖を使う。原版の独立窓の枠、システムメニューの移動コマンド、右端ドラッグ後の絶対座標、別倍率・複数画面と音響録音・聴取は保留。次は写真が掲載されていない原版の素材なし起動を本文で照合し、MacのStyleなしの入口と編集への復帰を確認する。[計画書](../plans/macos-original-gui-refinement-plan.md)
