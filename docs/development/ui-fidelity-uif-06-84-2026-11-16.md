# UIF-06-84 Signpost Group一覧とEnd／Enter

## 原版と比較入力

O。図30と図31はどちらも72×90 px。図30では `1` から `A` まで8行が見え、先頭の `1` が青い。図31はEnd後で、`6`、`7`、`A`〜`F` の8行が見え、末尾の `F` が青い。どちらも選択行に点線があり、右の薄い灰色の欄に細い縦のつまみがある。本文ではEnterでFを確定した。資料ハッシュは調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#signpost-の挿入cadence-トラック設定) · [図30](../../legacy/windows/docs/analysis/original-gui/figures/harm-30-signpost-options.jpg) · [図31](../../legacy/windows/docs/analysis/original-gui/figures/harm-31-signpost-last-option.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-84/reference.sha256)

L。UIF-06-83のProject2を複製した。入力は第2小節先頭のGroup 1・Cadenceオフ。変更前の1280 ptでは同じ候補順でEndとEnterも動作した。一覧は70×114 pt、1行14 ptで、右端に丸いつまみと上下矢印が出た。試行後にUndoして通常終了し、比較コピーの4ファイルは入力と全バイト・更新時刻が一致した。[比較入力](ui-fidelity-uif-06-83-2026-11-16.md#保存値と判定) · [変更前の先頭](../../local/evidence/ui-fidelity/UIF-06-84/baseline-list-start.jpg) · [変更前の末尾](../../local/evidence/ui-fidelity/UIF-06-84/baseline-list-end.jpg)

## 一覧と確定操作

I。既存の一覧とキー操作を使い、Signpost Groupだけに72×90 pt、1行11 pt、8行表示、青地と点線を適用した。右端は17 pt幅、つまみは通常時2 pt幅。矢印はポインタが重なったときに出し、つまみは操作中に太くなるようにした。寸法は原版の切り出しを参考にしたMac側の設計値。つまみの上下位置には原版図と数ptの差があり、原版のホバー時の描画は資料で未観測。保存済みのグループも、一覧を開いた時点で選択行が画面内に入るようにした。[一覧とスクロールバーの実装](../../apps/desktop/src/appearance/ProducerLook.cpp#L227) · [選択行の表示位置](../../apps/desktop/src/appearance/ProducerLook.cpp#L299)

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×で、先頭の `1`〜`A` とEnd後の `6`〜`F`、青い選択行とつまみの移動をそれぞれ目視した。両幅でEnterを押すと一覧が閉じ、Propertiesの値がFになった。通常幅でEnd後のEscはGroup 1に戻り、F4で一覧を開き直せた。つまみを下へドラッグすると末尾が見え、その後End／Enterで確定した。別起動後に一覧を開くと、両幅とも選択済みのFが末尾に見えた。共通部品を使うChordmap一覧の `Project2: Chordmap1 Major` も通常幅で再表示した。[通常幅の先頭](../../local/evidence/ui-fidelity/UIF-06-84/wide-list-start.jpg) · [狭幅のEnd直後](../../local/evidence/ui-fidelity/UIF-06-84/narrow-list-end.jpg) · [Esc後](../../local/evidence/ui-fidelity/UIF-06-84/wide-cancelled.txt) · [別起動で一覧を開いた直後](../../local/evidence/ui-fidelity/UIF-06-84/narrow-reopened-list.jpg) · [Chordmap一覧の再確認](../../local/evidence/ui-fidelity/UIF-06-84/wide-chordmap-list.txt)

## 保存値と判定

L。Fの確定後もCadenceはオフ。赤い位置線は `2:2:31`／`2:2:60` に残り、選択中の第2小節は黒地に白字の `F`。両幅でSegment1とProject2を保存して通常終了し、`--open` を指定せず別プロセスで再開した。独立したRIFF読取では `sgnp` の3072 clocksと0起点の小節1を確認した。2526バイトのSGPで値 `0x00000100`→`0x00000020` の2バイトだけが変更され、Chordmap参照と他の8トラックを保持。PROはSegment1のファイル時刻・サイズ欄の照合に一致し、CDP・Segment2は入力と全バイト・更新時刻が同じだった。別起動前後の各幅4ファイルの全バイト・更新時刻が一致した。Release CTest 145件成功。[確定後の選択](../../local/evidence/ui-fidelity/UIF-06-84/narrow-selection-detail.png) · [検証結果](../../local/evidence/ui-fidelity/UIF-06-84/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-84/ctest-release.log)

図30・31を目視し、資料は累計20／31。候補順、一覧の寸法と選択、End／Enter、保存と別起動を受入。原版の文字描画、つまみの位置とホバーの細部、原版生SGPとの直接比較は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
