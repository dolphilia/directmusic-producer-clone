# UIF-07-05 Repeat Patternの6候補

## 原版と変更前

O。図18を目視した。147×68 pxの一覧に `Random (default)`、`Repeat Same`、`Sequential from First`、`Sequential from Random`、`Shuffle`、`No Repeats` が並ぶ。約11 pxの行が6本あり、先頭のRandomは青地に白字で点線が見える。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#groove-level-と繰り返し) · [図18](../../legacy/windows/docs/analysis/original-gui/figures/evt-18-groove-repeat-options.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-05/original.sha256)

L。UIF-07-04の初期値を保存したProject2を複製した。macOS 15.6.1、Retina 2×のReleaseでSegment1の第2小節のGroovesを選びF11を押した。変更前も候補の表記・順序と初期選択は一致した。変更前の一覧は145×68 ptで、選択行の青が濃く、周囲の点線はなかった。↓で `Repeat Same` に移し、EscでRandomの値とRepeat Pattern欄のフォーカスが戻ることを確認した。[比較入力と保存値](ui-fidelity-uif-07-04-2026-11-16.md#保存別起動と判定) · [変更前の一覧](../../local/evidence/ui-fidelity/UIF-07-05/baseline-list.jpg) · [変更前のEsc後](../../local/evidence/ui-fidelity/UIF-07-05/baseline-escape.txt)

## 一覧とフォーカス

I・L。Signpost等の一覧で使用しているコンパクト表示をRepeat Patternに適用した。両幅で実測147×68 pt、行高11 pt。6候補が一度に見え、先頭のRandomに明るい青と点線が出た。アクセシビリティ上の一覧名にも `Repeat Pattern choices` が付いた。[Repeat Patternの設定](../../apps/desktop/src/editors/ProducerProperties.cpp#L4098) · [1280 ptの一覧](../../local/evidence/ui-fidelity/UIF-07-05/wide-list.jpg) · [900 ptの一覧](../../local/evidence/ui-fidelity/UIF-07-05/narrow-list.jpg) · [一覧の読み上げ順](../../local/evidence/ui-fidelity/UIF-07-05/narrow-list.txt)

L。1280 ptではクリックで開き、↓2回で `Sequential from First` に移動した。Esc後にOption＋↓で開き直すとRandomが選択されており、Endで `No Repeats` まで移動できた。900 ptでは↓1回で `Repeat Same` に移し、Esc後にF4とSpaceで開き直した。最後はRandomの行をクリックして閉じた。いずれも閉じた後に保存値がRandomで、フォーカスはRepeat Pattern欄に戻った。Cmd＋WでPropertiesを閉じると、両幅でTimelineの第2小節 `2:1:0` に戻った。[Sequentialの強調](../../local/evidence/ui-fidelity/UIF-07-05/wide-sequential-highlight.jpg) · [末尾の強調](../../local/evidence/ui-fidelity/UIF-07-05/wide-last-highlight.jpg) · [Esc後のフォーカス](../../local/evidence/ui-fidelity/UIF-07-05/wide-last-escape.txt) · [900 ptのクリック後](../../local/evidence/ui-fidelity/UIF-07-05/narrow-random-click.txt) · [Timelineへの復帰](../../local/evidence/ui-fidelity/UIF-07-05/narrow-closed.txt)

L・D。通常終了後、両幅の `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は比較入力と内容・更新時刻が一致した。`cmnd` の3072 clocksのコマンドはLevel 1、範囲0、繰り返し0を保持していた。Releaseビルドと `command_codec`、`transport_cues` を含むCTest 145件が成功した。[画面とファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-05/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-05/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-05/ctest-release.log)

図18を目視し、GrooveとLyric資料は累計5/21。候補一覧の表示を修正して受入。図の右上に見える矢印の重なり、字形、原版でのキー移動とEsc後のフォーカスは保留。次は図19のFill、Level 3、±1、Sequential from Firstを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-19-groove-sequential.jpg)
