# UIF-03-14 PBendの要約とレーンの展開

## 原版の根拠と受入条件

- O。5.3.0.900、96 DPI、1280×752 px、4/4、約150 px／小節、停止中。第1 PartにPBendを追加すると、淡黄色の約22 pxの要約行に `CC` と `PB` が表示され、時間領域に縦のグリッドは出ない。右端の四角を押すと、左上が `CC: PBend` になり、薄紫のラベル帯の下に灰色から白への濃淡が続く。展開後は約82 pxで、41 px付近に水平中心線があり、ピアノロールから縦の目盛りと赤い位置線が続く。[要約](../../local/evidence/ui-fidelity/UIF-03-14/original-summary.png) · [展開](../../local/evidence/ui-fidelity/UIF-03-14/original-expanded.png)
- O。後の2曲線の保存と再起動では、先に開いた第2 Partと、第1 Partを開き直したときのCCの展開が復元された。原版はPartの表示変更を `psqc` に保存した例がある。[保存と再起動](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-curves.md#取消保存別プロセスでの確認)
- L。変更前のMacでも要約 `PB` と展開 `CC: PBend`、約82 ptの高さ、中心線があった。追加直後の要約は灰色で細分線が通り、展開した左欄は単色の灰色。停止中の位置線は青かった。[変更前の要約](../../local/evidence/ui-fidelity/UIF-03-14/before-summary.jpg) · [変更前の展開](../../local/evidence/ui-fidelity/UIF-03-14/before-expanded.jpg)

1. 空の第1 Partから追加し、1280 ptと900 ptで要約、右端ボタン、展開後の左欄・高さ・中心線を照合する。展開したレーンで小節・拍・グリッドと編集位置がピアノロールにそろうことを確認する。
2. 開閉前後で他Partの展開と横位置、編集位置を確認する。右端のクリックを両幅で、Macで使えるキー操作も照合する。
3. レーン宣言を保存して、開閉と他Partの状態を別プロセスで照合する。開閉だけで宣言・ノート・Projectが変化しないことを確認する。

## 実装とReleaseでの照合

追加直後の要約行を淡黄色にし、`CC` と `PB` の帯では縦の小節線・拍線・細分線を止めた。展開すると `CC: PBend` が薄紫の16 ptのラベル帯に表示され、左欄と時間領域は灰色から白になる。既存の中心位置に中立色の線を描き、時間目盛りをピアノロールからつなげた。原版の図に合わせ、Timelineの停止中の編集位置線を共通で赤にした。[描画と開閉の実装](../../apps/desktop/src/editors/Timeline.cpp) · [原版とMac変更前後の同倍率比較](../../local/evidence/ui-fidelity/UIF-03-14/cc-comparison.png)

macOS 15.6.1、Retina 2倍。本体1280×828 ptと900×828 pt、子窓最大化、ツールバー2段、停止中、4/4・150 pt／小節。UIF-03-13で使ったPChannel 1／2／10の3 Part・4音の素材を複製し、第1 Partの空行からPBendを追加した。スクリーンショットから要約22 pt、展開82 pt、中心線はレーン上端から41 ptと測った。原版図17も境界間が82 px、中心が41 px。両幅のスクリーンショットで、小節・拍・細分線と赤い編集位置線がロールとCCで同じx座標にあることを、横スクロールの前後で照合した。[入力の作成手順](../../local/evidence/ui-fidelity/UIF-03-14/prepare.py) · [1280 ptの展開](../../local/evidence/ui-fidelity/UIF-03-14/main-expanded.jpg) · [900 ptで横スクロール後](../../local/evidence/ui-fidelity/UIF-03-14/narrow-both-expanded.jpg) · [画像の検査](../../local/evidence/ui-fidelity/UIF-03-14/verify.py)

| 条件 | Releaseでの操作と復元 |
| --- | --- |
| 1280 pt | 右端で開閉し、Tabで同じボタンへ移動した。Space→Return→Spaceで展開→折りたたみ→再展開し、ボタンにフォーカスが残った。他2 Partは閉じた状態。横位置655 ticks、編集位置4800 ticksを開閉前後で保持し、別プロセスで開いたPBendと両位置を復元した。[キー操作](../../local/evidence/ui-fidelity/UIF-03-14/main-key-expanded.jpg) · [別起動](../../local/evidence/ui-fidelity/UIF-03-14/main-reopen-expanded.jpg) |
| 900 pt | 第2 Partを開いたまま右端でPBendを開閉した。第2 Partは `No CC Tracks`、第3 Partは閉じた状態。横位置983 ticks、編集位置4800 ticksを保持した。第1 Partを閉じて終了すると、別プロセスで第2 Partが開いた状態に戻った。第1 Partを開くと `PB` の要約が出て、右端から再展開できた。[別起動の第2 Part](../../local/evidence/ui-fidelity/UIF-03-14/narrow-reopen-part-two.jpg) · [復元した要約](../../local/evidence/ui-fidelity/UIF-03-14/narrow-reopen-pb-summary.jpg) |

両幅で開閉前後と別起動後のSGPが全バイト一致した。空の入力から増えたのはPChannelフィールド0・種別3の `qCCL` 1件だけで、4音の `evtl` と他のRIFFリーフは一致した。ProjectとSegment2のSHA-256も入力と一致。ReleaseビルドとCTest 144件が成功し、候補ZIP内の実行ファイルが検証候補と一致した。[照合結果](../../local/evidence/ui-fidelity/UIF-03-14/verification.json) · [1280 ptの表示設定](../../local/evidence/ui-fidelity/UIF-03-14/main-saved-view.xml) · [900 ptの表示設定](../../local/evidence/ui-fidelity/UIF-03-14/narrow-saved-view.xml) · [CTest](../../local/evidence/ui-fidelity/UIF-03-14/ctest-release.log) · [候補ZIPのSHA-256](../../local/evidence/ui-fidelity/UIF-03-14/release-archive.sha256)

### 受入と残差

PBの要約・展開・中心線・目盛りと、両状態の保存後の復元を受入。文字と配色は原版JPEGからの近似。Macは開閉をProjectと文書の組に対応するローカル設定に保存する。原版で確認された `psqc` の表示状態の相互移行と、原版の開閉ボタンのキー操作は未照合。今回追加したのはレーン宣言で、曲線の描画と発音は次のケースの対象となる。[原版の後続の復元](../../local/evidence/ui-fidelity/UIF-03-14/original-reopened.png) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-03-14/accessibility.json)
