# UIF-07-29 挿入済み上段MarkerのMark Range

## 原版と比較入力

O。図51を目視した。96 DPIの148×72 pxの子メニューに、`Measures`、`Beats`、`Grids` が22 px間隔で並ぶ。本文は挿入済み上段Markerから `Mark Range` を開き、Esc 1回目で子、2回目で親が閉じると記す。図51は子メニューだけを切り出しており、親に対する上下位置は記録されていない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図51](../../legacy/windows/docs/analysis/original-gui/figures/evt-51-marker-range-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-29/original.sha256)

L。UIF-07-28のProject2を幅別に複製し、Retina 2×のReleaseで停止中のSegment1を開いた。第2小節第2拍第3 Gridの上段で右クリックし、`Mark Range` に移動して右キーで開いた。変更前は134×70 ptで3項目の順序は一致し、Esc 1回で親子が同時に閉じた。[比較入力](ui-fidelity-uif-07-28-2026-11-16.md#保存値と判定) · [変更前の子メニュー](../../local/evidence/ui-fidelity/UIF-07-29/baseline-child-crop.png) · [変更前のEsc直後](../../local/evidence/ui-fidelity/UIF-07-29/baseline-esc.txt)

## 外寸と1回目のEsc

I・L。Markerメニューの子メニューを148×72 ptとし、22 ptの行を3行表示した。子からのEscを左キーと同じ経路へ渡し、親の強調とフォーカスを復元した。1280／900 ptの両幅で子が親の右に接して表示され、右キーで `Measures`、下キーで `Beats`、`Grids` が順に強調された。Escを1回押すと子が閉じ、親の `Mark Range` が強調されたままフォーカスを受け取った。その状態から右キーで再び `Measures` を表示できた。1280 ptでは左キーとアクセシビリティ経由の再表示・復帰も照合した。[実装](../../apps/desktop/src/editors/Timeline.cpp#L33) · [1280 ptの親子](../../local/evidence/ui-fidelity/UIF-07-29/wide-parent-child-crop.png) · [900 ptの親子](../../local/evidence/ui-fidelity/UIF-07-29/narrow-parent-child-crop.png) · [Esc後のフォーカス](../../local/evidence/ui-fidelity/UIF-07-29/narrow-esc-child.txt)

## 保存値と判定

L・D。3項目は実行せずに検証を終えた。変更前と修正後の全コピーで通常終了を確認し、`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻が入力と一致した。Group 1の `LIST:MARK` には `play`・`vals` が4224 clocksに各1件あり、Lyricの2件と他トラックを保持した。診断値は編集カーソル4301 clocks、Offset `00:00:02.800`、Transport起動0回。Releaseのコンパイル・リンクとCTest 145件が成功した。[画像とRIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-29/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-29/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-29/ctest-release.log)

図51を目視し、MarkerとMute資料は累計8/27。3項目の順序と有効状態、外寸、Esc 1回目の選択復帰を修正して受入。原版との上下位置の照合、字形と枠線の細部、ポインターを滞留させて子を開く経路は保留。次は図53に沿ってEscを2回押し、Timelineに戻ったときの上下のイベント、上段の選択とフォーカスを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-53-marker-range-cancel.jpg)
