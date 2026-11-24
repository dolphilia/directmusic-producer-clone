# UIF-07-23 Markerを挿入した直後のProperties

## 原版と比較入力

O。図43の391×200 px（96 DPI）の窓を目視した。`Marker/Enter Switch Point` の1タブにType `Marker`、Measure／Beat／Grid／Tick `2／2／3／0`。Typeにはドロップダウン矢印がなく、時刻の4欄には上下スピンが付く。本文は空の上段でInsert Markerを選ぶとこのモデルレス窓が開くと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図43](../../legacy/windows/docs/analysis/original-gui/figures/evt-43-marker-insert.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-23/original.sha256)

L。UIF-07-22の空のMarkerを含むProject2を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。停止中のSegment1の第2小節第2拍第3 Gridで照合した。変更前の1280 ptではTypeと4値が一致した。窓は391×227 ptで、5タブ、幅の広い時刻欄と独立した矢印が並んだ。[比較入力](ui-fidelity-uif-07-22-2026-11-16.md#保存値と判定) · [変更前の窓](../../local/evidence/ui-fidelity/UIF-07-23/baseline-properties.jpg)

## 配置、挿入とフォーカス

I・L。Marker選択時に391×200 ptの窓と1タブを使い、既存の入力欄とクラシック表示のスピンでType・時刻欄を組み直した。窓上端を基準にした入力枠の開始位置は原版・Macともx=93、y=68／100／122／144／166論理単位。原版の濃い枠線は各開始位置の1 px下だった。Type欄は編集不可で、タブ名と4つの数値、上下スピンが両幅で収まった。[項目の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L6103) · [1280 ptの窓](../../local/evidence/ui-fidelity/UIF-07-23/wide-properties-1x.png) · [900 ptの窓](../../local/evidence/ui-fidelity/UIF-07-23/narrow-properties-1x.png)

L。1280 ptはクリック、900 ptは↓／ReturnでInsert Markerを選んだ。直後にMarker/Enter Switch Point Propertiesを開き、タブがフォーカスを持った。Tabで時刻欄へ進み、1280 ptは上スピン、900 ptは↑でTickを0から1へ変更。閉じるボタン／Cmd＋WでTimelineへ戻り、Undo 1回でTick 0、もう1回で空の上段とInsert Marker有効を復元した。1280 ptでは共用部品を使うTempo Propertiesの120.00とスピンの表示も確認した。[挿入直後のフォーカス](../../local/evidence/ui-fidelity/UIF-07-23/narrow-inserted.txt) · [900 ptのTick変更](../../local/evidence/ui-fidelity/UIF-07-23/narrow-step.txt) · [1280 ptのTick復元](../../local/evidence/ui-fidelity/UIF-07-23/wide-tick-restored.txt) · [Undo後のメニュー](../../local/evidence/ui-fidelity/UIF-07-23/wide-restored-menu.txt) · [Tempoの確認](../../local/evidence/ui-fidelity/UIF-07-23/wide-tempo-control.txt)

## 保存値と判定

L・D。幅別の3ファイルは内容・更新時刻が入力と一致した。独立した確認用コピーを挿入後に保存し、`LIST:MARK` の `play` にstride 4、4224 clocksの1件だけが追加されたことを確認した。別の9トラックとMarkerトラックのヘッダーを保持し、Undoして保存するとSegment1.sgpが入力と全バイト一致した。確認用コピーのProject2.proの最終差分はSegment1の参照更新時刻のみ。比較でTransportは起動せず、Release CTest 145件が成功した。[画像・キー入力・RIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-23/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-23/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-23/ctest-release.log)

図43を目視し、MarkerとMute資料は累計2/27。窓の寸法・欄の配置と1タブ、挿入時の時刻、スピンとフォーカス、Undoとファイル保持を修正して受入。タイトルバー・書体・スピン枠の描画差と原版のキー経路は保留。次は図44を使い、窓を閉じた直後の上段の赤い小矩形を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-44-marker-upper.jpg)
