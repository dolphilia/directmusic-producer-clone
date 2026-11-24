# UIF-03-03 ルーラー範囲とShift+右

## 原版の根拠と受入条件

- O。5.3.0.900、96 DPI、4/4、約96 px／小節。第2小節先頭から第4小節先頭までドラッグすると第2〜3小節のルーラーが黒く反転する。画像では範囲上端が暗い青、下端が黒で、選択範囲外は薄黄色。数字は白く、下のピアノロールは反転しない。[原版の範囲](../../legacy/windows/docs/analysis/original-gui/figures/sel-12-ruler-range.jpg)
- O。Shift+右で範囲の両端は同じ。編集位置の赤い線が右に約6 px動き、Offsetは2.000秒から2.125秒。4/4・120 BPMの1拍768 ticksでは1グリッドの192 ticksに相当する。[原版の移動後](../../legacy/windows/docs/analysis/original-gui/figures/sel-13-ruler-shift-right.jpg)
- L。変更前のReleaseでもカーソルは3072→3264 ticksとなり、選択範囲は第2〜3小節に残った。範囲外は橙色寄り、範囲内は黒一色、停止中の位置線は青。[変更前](../../local/evidence/ui-fidelity/UIF-03-03/before-right.jpg)

1. 原版の範囲と移動後を同じ素材条件で照合する。両端と編集カーソルを別々に計測し、ルーラー内の反転と位置線の移動を確認する。
2. Shift+左で同じ範囲のまま1グリッド戻り、次の単独クリックで範囲が解除されることを確認する。900 pt幅で横スクロールした状態と逆向きのドラッグでも確認する。
3. 操作前後でProjectと文書のSHA-256を照合する。

## 実装とReleaseでの照合

ルーラーの選択時は薄黄色から白、時間範囲内は濃紺から黒のグラデーションを描く。範囲内の小節番号は白。ルーラー選択中の編集位置線を暗い赤にした。既存のキー操作で使うGridは4/4・1拍4分割で192 ticks。比較にはUIF-03-02のProjectを複製し、停止中、120 BPM、96 pt／小節、子窓最大化とした。macOS 15.6.1、Retina 2倍、本体1280×828 ptと900×828 pt。[原版・変更前・変更後](../../local/evidence/ui-fidelity/UIF-03-03/ruler-range-comparison.png) · [初期設定](../../local/evidence/ui-fidelity/UIF-03-03/initial.settings) · [描画の実装](../../apps/desktop/src/editors/Timeline.cpp)

| 操作 | Releaseでの観測（L） |
| --- | --- |
| 1280 ptのドラッグ | 第2〜3小節の範囲は3072〜9216 ticks。カーソルは3072 ticks、Offsetは2.000秒。ピアノロール内のカーソルから離れた200×84 Retina pxの切り出しは範囲選択前と一致した。[ドラッグ後](../../local/evidence/ui-fidelity/UIF-03-03/after-range.jpg) |
| Shift+右とShift+左 | 範囲の両端は画面上の734、1118 Retina pxで一致した。赤い位置線は734→746→734 Retina px、カーソルは3072→3264→3072 ticks、Offsetは2.000→2.125→2.000秒。[右へ](../../local/evidence/ui-fidelity/UIF-03-03/after-right.jpg) · [左へ](../../local/evidence/ui-fidelity/UIF-03-03/after-left.jpg) |
| 900 pt・横スクロール・逆ドラッグ | 左端を512 ticks進め、第4小節から第2小節へ逆向きにドラッグした。画面上の両端は702、1086 Retina pxで同じ3072〜9216 ticks。Shift+右とShift+左で位置線だけが702→714→702 Retina pxへ動いた。[逆向きの選択](../../local/evidence/ui-fidelity/UIF-03-03/narrow-reverse-range.jpg) · [右へ](../../local/evidence/ui-fidelity/UIF-03-03/narrow-right.jpg) |
| 単独クリック | 1280 ptと900 ptでルーラーの第3小節後半をクリックすると範囲が消え、カーソルは7680 ticks、Offsetは5.000秒。続けてTimeSigを選択したときの帯も確認した。[解除](../../local/evidence/ui-fidelity/UIF-03-03/after-cleared.jpg) · [900 ptで解除](../../local/evidence/ui-fidelity/UIF-03-03/narrow-cleared.jpg) · [TimeSig選択](../../local/evidence/ui-fidelity/UIF-03-03/after-timesig.jpg) |

撮影したルーラーの暗い帯の境界を小節線と照合し、編集カーソルは画面の赤い線・Offset・診断のtick値で確認した。入力Projectと2文書は終了後もSHA-256が一致。ReleaseビルドとCTest 144件が成功し、ZIP内の実行ファイルは検証候補と一致した。[独立検査](../../local/evidence/ui-fidelity/UIF-03-03/verification.json) · [検査コード](../../local/evidence/ui-fidelity/UIF-03-03/verify.py) · [原版資料のSHA-256](../../local/evidence/ui-fidelity/UIF-03-03/original.sha256) · [CTest](../../local/evidence/ui-fidelity/UIF-03-03/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-03/release-archive.sha256)

### 受入と残差

ルーラーの反転範囲、Shift+右で範囲を保ったまま1グリッド進む操作と解除を受入。濃紺の強さと赤い位置線は原版JPEGの画素から近似した。Shift+左と逆向きのドラッグはMac版で照合した。原版でのキー移動の観測はShift+右1回で、拍子やSnap設定を変えた場合の挙動は未観測。停止中の表示と選択を対象とし、発音試験は未実施。SEG-05の全15点の確認は[UIF-03-02](ui-fidelity-uif-03-02-2026-11-13.md)に記録した。
