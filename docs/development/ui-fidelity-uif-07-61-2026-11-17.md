# UIF-07-61 Echo1のWetDryMixの展開表示

## 原版と比較入力

O。図39（1280×752 px）を目視した。Wave直下の行は右端の四角を押すとマイナス表示に変わり、横罫線は251／333 pxで間隔は82 px。左のヘッダーは `1: 11: Echo1:W…` と途中まで見える。値領域では短いSegmentの幅に拍線と細いグリッドがあり、同じ列の上から下へ連続する。左側とSegment内の灰色は下へ向かって白に近づき、Segmentの右は白い。原版の戻し操作の直後と正確なキーフォーカスは未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [図39](../../legacy/windows/docs/analysis/original-gui/figures/param-39-expanded.jpg) · [原版の行の拡大](../../local/evidence/ui-fidelity/UIF-07-61/original-expanded-detail.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-61/original.sha256)

D。UIF-07-60で保存・別起動を確認した幅別のProjectを複製した。独立した設定のReleaseでFileから各Projectを開いた。SfxAlarmにはGroup 1のWaveと `Echo1 / WetDryMix` が各1件あり、曲線は0件。原版の調査用コピーとの同一性は未確認。[保存済み比較入力の来歴](ui-fidelity-uif-07-60-2026-11-17.md#保存別起動と判定) · [今回のファイル選択](../../local/evidence/ui-fidelity/UIF-07-61/wide-file-selection.txt)

## 展開と折りたたみ

L・I。修正前は82 ptに展開したあとも22 pt位置の横罫線と時間領域の `WetDryMix` が残り、下は単色の灰色で拍線だけが見えた。展開中だけ `WetDryMix` を左ヘッダーのEcho1に続けて表示し、値領域を行全体にした。左ヘッダーとSegment内にグラデーションを描く。Parameter Control Trackに対応する拍子と表示倍率から得たグリッド・拍線は、Segmentの時間範囲内に収める。両幅でRetina画像の横罫線は496／660 px、Segment内に拍線2本と細いグリッド9本を確認した。字形によるヘッダーの切れ方、Segmentの表示幅、罫線と色は近似。[修正前の行](../../local/evidence/ui-fidelity/UIF-07-61/before-expanded-detail.png) · [展開時の描画](../../apps/desktop/src/editors/Timeline.cpp#L3853) · [1280 ptでの展開](../../local/evidence/ui-fidelity/UIF-07-61/wide-expanded-detail.png) · [900 ptでの展開](../../local/evidence/ui-fidelity/UIF-07-61/narrow-expanded-detail.png)

L。両幅で左ヘッダーを選んでから同じ右端のボタンを2回クリックし、四角からマイナスに変わり、再び四角に戻ることを確認した。22 ptの行に戻ると時間領域に `WetDryMix` が再表示された。ヘッダーの選択を保持し、クリックを挟まずにOption＋右で編集位置が `1:1:0` から `1:1:1` へ進んだ。[900 ptの折りたたみ直後](../../local/evidence/ui-fidelity/UIF-07-61/narrow-recollapsed-detail.png) · [折りたたみ後のキー入力](../../local/evidence/ui-fidelity/UIF-07-61/narrow-focus.txt)

## 判定

修正して受入。両幅で比較入力21ファイルの内容・更新時刻を保持し、RIFFでGroup 1、PChannel 11の対象1件と曲線0件を確認した。ReleaseビルドとCTest 145件に成功。Parameter Control資料の13/33図を照合した。展開中のメニュー、描画と演奏は後続のケースで確認する。[検証結果](../../local/evidence/ui-fidelity/UIF-07-61/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-61/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-61/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
