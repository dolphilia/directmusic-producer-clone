# UIF-07-25 同じGridの下段にEnter Switch Pointを挿入する

## 原版と比較入力

O。図47の391×200 px（96 DPI）のPropertiesを目視した。Typeは `Enter Switch Point`、Measure／Beat／Grid／Tickは `2／2／3／0`。1タブに矢印のないType欄と上下スピン付きの4欄が収まる。本文は上段Markerと同じ横位置の下段を左クリックしてInsertを押したと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図47](../../legacy/windows/docs/analysis/original-gui/figures/evt-47-switch-point-insert.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-25/original.sha256)

L。UIF-07-24で上段Markerを保存したProject2を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。停止中のSegment1で下段の第3 Gridを選択した。変更前はメニューからTypeと4つの時刻欄を表示できた。Computer UseのInsertキー送出はmacOSで未対応と返り、Option＋Returnを押しても下段は空のままだった。[比較入力](ui-fidelity-uif-07-24-2026-11-16.md#保存別起動と判定) · [Insertキーの結果](../../local/evidence/ui-fidelity/UIF-07-25/baseline-insert-key-error.txt) · [変更前のOption＋Return後](../../local/evidence/ui-fidelity/UIF-07-25/baseline-option-return.txt) · [変更前のメニュー経由](../../local/evidence/ui-fidelity/UIF-07-25/baseline-properties.jpg)

## キー操作と配置

I・L。Marker行で、他のトラックにあるmacOSのOption＋Returnを挿入に割り当て、上下段の挿入項目に `⌥↵` を表示した。1280／900 ptの両方で下段を左クリックしてOption＋Returnを押すと、Propertiesが開き、タブにフォーカスが入った。1280 ptでReturn単独を押したときはTimelineの選択と文書を保持した。[キーの実装](../../apps/desktop/src/editors/Timeline.cpp#L6441) · [メニューのキー表記](../../local/evidence/ui-fidelity/UIF-07-25/wide-shortcut-crop.png) · [挿入直後のフォーカス](../../local/evidence/ui-fidelity/UIF-07-25/narrow-inserted.txt)

L。既存の391×200 ptの共通窓で、Type `Enter Switch Point` と `2／2／3／0` を両幅で確認した。Type、Measure、Beat、Grid、Tickの上辺の濃線はMacでy=68／100／122／144／166 pt、原版ではy=69／101／123／145／167 px。TabでMeasure欄へ進み、閉じるボタン／Cmd＋WでTimelineに戻った。挿入済みの下段で再度Option＋Returnを押しても、同じ選択を保った。1回のUndoで下段だけが空になり、上段を選んでF11を押すとType `Marker` と同じ時刻を表示した。[1280 ptの画面](../../local/evidence/ui-fidelity/UIF-07-25/wide-properties-1x.png) · [900 ptの画面](../../local/evidence/ui-fidelity/UIF-07-25/narrow-properties-1x.png) · [Tab後の値](../../local/evidence/ui-fidelity/UIF-07-25/narrow-tab.txt) · [Undo後の下段メニュー](../../local/evidence/ui-fidelity/UIF-07-25/narrow-empty-after-undo-menu.txt) · [上段に戻したProperties](../../local/evidence/ui-fidelity/UIF-07-25/narrow-upper-properties.jpg)

## 保存値と判定

L・D。幅別の3ファイルは入力と内容・更新時刻が一致した。確認用コピーでは挿入後にSegment1とProject2を保存し、Group 1の `LIST:MARK` に `play` と `vals` が各1件、どちらも4224 clocksであることを確認した。追加は `vals` の16バイトで、`play` のレコード、他の9トラックとSegment2を保持した。Undo後に保存したSegment1は入力と全バイト一致した。Project2の差はSegment1参照のサイズと更新時刻に限られた。Transport起動は0回。Releaseのコンパイル・リンクとCTest 145件が成功した。[画面とRIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-25/verification.json) · [2件の保存版](../../local/evidence/ui-fidelity/UIF-07-25/roundtrip-inserted/Segment1.sgp) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-25/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-25/ctest-release.log)

図47を目視し、MarkerとMute資料は累計4/27。下段選択からキーでの挿入、Type・時刻欄・フォーカス、Undo後の上段保持を修正して受入。Macのキー割当、タイトルバー・字形・スピン枠の差を記録した。次は図48の、Propertiesを閉じた後に同じGridへ上下2件が並ぶ表示を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-48-marker-and-switch-point.jpg)
