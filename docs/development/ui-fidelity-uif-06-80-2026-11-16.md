# UIF-06-80 Chordmap候補の選択とEsc

## 原版と比較入力

O。図71は224×13 pxの一覧に `Project2: Chordmap1 Major` が1行表示された状態。図72では下矢印で行が青くなり、図73ではEscで一覧が閉じても参照欄に候補名が青く残る。図74ではモデルレスの閉鎖後、第1小節に白字の `Chordmap1` と黒い選択が残る。本文と4枚のSHA-256を調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#参照先の作成esc-と-undoredo) · [図71](../../legacy/windows/docs/analysis/original-gui/figures/harm-71-reference-options-with-source.jpg) · [図72](../../legacy/windows/docs/analysis/original-gui/figures/harm-72-map-option-highlighted.jpg) · [図73](../../legacy/windows/docs/analysis/original-gui/figures/harm-73-reference-option-cancelled.jpg) · [図74](../../legacy/windows/docs/analysis/original-gui/figures/harm-74-reference-after-escape.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-80/reference.sha256)

L。UIF-06-79で保存したProject2を複製し、macOS 15.6.1のRelease、1280／900 pt、Retina 2×、子窓最大化、停止中のSegment1を使った。第1小節は参照未割当の `Empty`。変更前は一覧の候補名が `Project2: Chordmap1` で、下矢印で選択してもEscで参照欄は空白に戻り、Timelineは `Empty` のままだった。[比較入力](ui-fidelity-uif-06-79-2026-11-16.md#保存値と判定) · [変更前の候補](../../local/evidence/ui-fidelity/UIF-06-80/baseline-highlight.jpg) · [変更前のEsc後](../../local/evidence/ui-fidelity/UIF-06-80/baseline-timeline-detail.png)

## 一覧とEsc

I。CDPの `perh` から音階を読み、主音に対する音程が長音階と一致した場合に候補名へ `Major` を付けるようにした。表示名と文書名を区別し、第1小節のラベルと保存参照には文書名 `Chordmap1` を使う。Chordmapの一覧は1行13 pt高とし、キーボードで選択が変わった場合はEscでその候補を確定する。候補が選ばれていないときと、現在と同じ項目を選んでいるときは一覧を閉じるだけ。ほかの一覧のEscは以前の動作を保つ。[候補名の実装](../../apps/desktop/src/Main.cpp#L1430) · [一覧のキー処理](../../apps/desktop/src/appearance/ProducerLook.cpp#L289) · [DirectX SDKのChordmapデータ](https://documentation.help/DirectMusic/dmusiochordmap.htm)

L。両幅で `Empty` を選んでF11を押し、空の参照欄を開いた。1件の白い候補一覧からEscを押すと空欄に戻った。再び一覧を開いて下矢印を押すと候補が青くなり、Escで一覧が閉じた後も `Project2: Chordmap1 Major` と青いフォーカスが欄に残った。モデルレスの×で閉じると、第1小節は黒く選択されたまま、白字が `Chordmap1` になった。Segment1.sgpには未保存の印が付き、明示保存前のファイルは入力とバイト一致した。[1280 ptの候補一覧](../../local/evidence/ui-fidelity/UIF-06-80/wide-options.jpg) · [下矢印後](../../local/evidence/ui-fidelity/UIF-06-80/wide-highlight.jpg) · [900 ptのEsc後](../../local/evidence/ui-fidelity/UIF-06-80/narrow-retained-detail.jpg) · [モデルレス閉鎖後](../../local/evidence/ui-fidelity/UIF-06-80/narrow-timeline-detail.png)

## 保存値と判定

L。両幅でSegmentとProjectを保存し、起動引数でファイルを指定せず別PIDで復元した。Timelineに `Chordmap1` が戻り、F11で参照名を読めた。同じ候補を表示してそのままEscで閉じても文書はクリーンで、4ファイルは別起動前後で全バイト・更新時刻が一致した。[復元したセル](../../local/evidence/ui-fidelity/UIF-06-80/wide-relaunch-detail.png) · [復元した参照欄](../../local/evidence/ui-fidelity/UIF-06-80/narrow-relaunch-properties.txt)

L。独立したRIFF読取で `pftr/pfrf` の `stmp=0`、追加された `DMRF` の `Chordmap1`、相対ファイル名 `Chordmap1.cdp`、CDPおよびPROと同じ文書GUIDを確認した。Segment1は128バイト増え、他の8トラックとSegmentの他チャンクは全バイト一致。PROの差はSegment1のサイズと保存時刻だけで、CDP・Segment2は初期入力と全バイト・更新時刻が一致した。Release CTestは145件すべて成功した。[ファイルとPIDの照合](../../local/evidence/ui-fidelity/UIF-06-80/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-80/ctest-release.log) · [DirectX SDKのChordmap Track](https://documentation.help/DirectMusic/chordmaptracklist.htm)

図71〜74を目視し、資料は累計13／31。候補名、下矢印の選択、Escとモデルレスの閉鎖後の割当、保存・別起動を修正して受入。原版で観測された設計用 `jzfr` のバイト構造はChordmapの保存実物で照合できておらず、Macの今回の参照は `stmp` と `DMRF` で保存した。`jzfr` の生成と原版SGPとの直接比較、複数候補や長音階以外の表示規則は保留。一覧幅は原版224 pxに対してMacは欄と同じ222 ptを採用した。Undo／Redoは図75・76で照合する。[原版の保存記述](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#保存と別起動) · [資料台帳](../plans/macos-original-gui-source-register.md)
