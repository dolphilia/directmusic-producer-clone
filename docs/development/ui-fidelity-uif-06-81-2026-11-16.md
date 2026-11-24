# UIF-06-81 Chordmap割当のUndo／Redoとダブルクリック

## 原版と比較入力

O。図75ではCtrl+Zで第1小節の割当が `Empty` に戻り、図76ではCtrl+Yで `Chordmap1` が戻る。どちらも行の選択は解除され、淡い背景に黒字のラベルと小節内の拍線が見える。赤い位置線とProject Tree、他トラックの表示は同じ。本文では割当済みの参照ラベルのダブルクリックで選択セルが黒くなり、Segmentが前面に残ったと記録されている。本文と2枚のSHA-256を調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と照合した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#参照先の作成esc-と-undoredo) · [図75](../../legacy/windows/docs/analysis/original-gui/figures/harm-75-reference-undone.jpg) · [図76](../../legacy/windows/docs/analysis/original-gui/figures/harm-76-reference-redone.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-81/reference.sha256)

L。UIF-06-79の未割当Project2を複製し、macOS 15.6.1のRelease、1280／900 pt、Retina 2×、子窓最大化、停止中のSegment1で比較した。変更前もCtrl+Z／Ctrl+Yで文書データは切り替わった。未選択のセルは単色背景で拍線が隠れ、割当済みラベルのダブルクリックで `Chordmap Properties` が前面に出た。変更前の試行はUndoで元の内容に戻して通常終了し、検証用コピーの4ファイルの全バイト・更新時刻が一致した。[比較入力](ui-fidelity-uif-06-79-2026-11-16.md#保存値と判定) · [変更前のUndo](../../local/evidence/ui-fidelity/UIF-06-81/baseline-undone-detail.png) · [変更前のRedo](../../local/evidence/ui-fidelity/UIF-06-81/baseline-redone-detail.png) · [変更前のダブルクリック](../../local/evidence/ui-fidelity/UIF-06-81/baseline-double-click.jpg)

## Undo／Redoと参照セルの選択

L。未選択の参照セルは下に描かれた行背景と拍線を使い、選択セルは従来の黒い背景と白字を使う。割当済みセルのダブルクリックはセルの選択と位置線の移動で終わるようにした。両幅でUIF-06-80と同じ下矢印・Escの手順から割当を保存した。Editには `Undo Assign Chordmap`、Undo後には `Redo Assign Chordmap` が出た。Ctrl+Zで未選択の `Empty`、Ctrl+Yで未選択の `Chordmap1` になり、拍線とその横の背景を画素で確認した。位置表示は通常幅で `1:1:553`、狭幅で `1:1:580` のまま。UndoとRedoの直後はそれぞれ、直前に保存した状態との差を示す印がSegment1.sgpに出た。[通常幅のUndo](../../local/evidence/ui-fidelity/UIF-06-81/wide-undone-detail.png) · [狭幅のRedo](../../local/evidence/ui-fidelity/UIF-06-81/narrow-redone-detail.png) · [Redoのメニュー項目](../../local/evidence/ui-fidelity/UIF-06-81/narrow-redo-menu.txt) · [参照セルの描画](../../apps/desktop/src/editors/Timeline.cpp#L4801)

L。Redoを保存してからラベルをダブルクリックすると、第1小節が黒くなり、赤い位置線がクリック位置へ移った。Segment1が前面に残り、保存状態はクリーンだった。F11で `Project2: Chordmap1 Major` を表示できた。Macではこの操作を割当済みのセル全体に適用した。原版のダブルクリック範囲の記録はラベル上の操作のみ。[通常幅のダブルクリック](../../local/evidence/ui-fidelity/UIF-06-81/wide-double-click-detail.png) · [狭幅のF11](../../local/evidence/ui-fidelity/UIF-06-81/narrow-properties.jpg) · [ダブルクリックの実装](../../apps/desktop/src/editors/Timeline.cpp#L5805)

## 保存値と判定

L。両幅で割当後、Undo後、Redo後にSegment1を個別に保存し、3時点の実ファイルを照合した。Undoの2386バイトはUIF-06-79の入力と全バイト一致。Redoの2514バイトは同じ実行で保存した割当直後と、各幅のUIF-06-80保存版に全バイト一致した。独立したRIFF読取で時刻0の参照、CDPのGUID、名前と相対ファイル名、他の8トラックを確認。CDPとSegment2.sgpは作業前後で全バイトと更新時刻が一致し、PROの変更はSegment1の時刻とサイズの欄だけだった。別起動で `Chordmap1` とF11の参照欄が戻り、各幅4ファイルの全バイトと更新時刻が一致した。Release CTestは145件すべて成功した。[Undo・Redo・RIFF・PIDの照合](../../local/evidence/ui-fidelity/UIF-06-81/verification.json) · [別起動のセル](../../local/evidence/ui-fidelity/UIF-06-81/narrow-relaunch-detail.png) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-81/ctest-release.log)

図75・76を目視し、資料は累計15／31。Undo／Redoの表示と拍線、割当済みセルのダブルクリック、保存と別起動を修正して受入。原版のラベル外のヒット範囲、外観の細部、`jzfr` と原版生SGPとの直接比較は保留。合成入力のSignpost Trackは空で、原版図にある `^F` はSignpostのケースで扱う。[資料台帳](../plans/macos-original-gui-source-register.md)
