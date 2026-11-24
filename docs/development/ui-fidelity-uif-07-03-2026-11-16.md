# UIF-07-03 空のGrooves行で第2小節のメニューを開く

## 原版と比較入力

O。図13を目視した。226×284 pxのメニューには、Cut／Copy／Paste／Select All、Insert／Delete、Add Track(s)...／Delete Track(s)、Horiz Zoom In／Out、Propertiesの5組がある。Insertは黒字でDeleteは灰色。右列にはIns、Del、I、O、F11などのキー案内が並ぶ。本文では空の第2小節を右クリックしたとき、行は淡黄色で小節全体は黒い。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#groove-level-と繰り返し) · [図13](../../legacy/windows/docs/analysis/original-gui/figures/evt-13-groove-empty-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-03/original.sha256)

L。UIF-07-02の保存版Project2を幅別に複製した。macOS 15.6.1、Retina 2×のReleaseで、子窓を最大化し、Sequence 3本を折りたたんだ。比較開始時は第2小節後方 `2:3:717`。変更前にも右クリックで `2:1:0` に移り、第2小節全体の黒い選択と行の淡黄色が出た。Grooves見出しは淡い紫のままだった。旧メニューにはInsert、Delete、Add Track(s)...、Propertiesがあり、項目の組とキーの右列が不足していた。[比較入力と保存値](ui-fidelity-uif-07-02-2026-11-16.md#保存と別起動) · [変更前のEsc後](../../local/evidence/ui-fidelity/UIF-07-03/baseline-groove-escape.jpg)

## 小節選択とメニュー

I・L。Groovesの見出しにも行の淡黄色を反映した。他のTimeline行で使うメニューをGroovesの右クリックにも適用し、4つの区切り、5組の項目、キーの右列を描いた。Insertの可否には選択中のトラックと小節を使い、Deleteはその小節にイベントがあるときに有効にした。Horiz Zoom In／OutはメニューとI／Oで既存の横ズームを呼ぶ。両幅の画像で実測したメニュー枠は224×282 pt。[メニュー実装](../../apps/desktop/src/editors/Timeline.cpp#L3220) · [選択色](../../apps/desktop/src/editors/Timeline.cpp#L4627) · [1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-03/wide-menu-crop.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-03/narrow-menu-crop.png)

L。1280 ptは第2小節第3拍、900 ptは第1拍の途中から右クリックした。両幅で第2小節先頭へ移り、見出しと行が淡黄色になり、第2小節だけが黒くなった。空小節のInsertは有効でDeleteは無効。1280 ptで灰色のDeleteをクリックしてもメニューは開いたままだった。900 ptでは↓でInsertが選ばれた。両幅でEscを押すとメニューが閉じ、追加のクリックなしでI／OがTimelineに届いた。小節幅は150→187.5→150 ptで、位置 `2:1:0` と第2小節の選択を保持した。[1280 ptの全体](../../local/evidence/ui-fidelity/UIF-07-03/wide-menu.jpg) · [無効なDeleteを押した後](../../local/evidence/ui-fidelity/UIF-07-03/wide-disabled-delete.txt) · [900 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-03/narrow-escape.jpg) · [横ズーム](../../local/evidence/ui-fidelity/UIF-07-03/narrow-key-zoom-in.jpg)

## 操作後の保存状態

L・D。900 ptの比較コピーでメニューを開き直して↓／Returnを押し、Insertから `Groove Level Properties` が開くことを確認した。追加した小節ではDeleteが有効でInsertが無効になった。Undo後は、空小節のメニューと未保存印のない文書に戻った。通常終了後の両幅の `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は、それぞれの入力と全バイトおよび更新時刻が一致した。空の `cmnd` を保持したことも照合した。Releaseビルドと `command_codec`、`transport_cues` を含むCTest 145件が成功した。[Insertの実行先](../../local/evidence/ui-fidelity/UIF-07-03/narrow-insert-dispatch.txt) · [イベントがある小節のメニュー](../../local/evidence/ui-fidelity/UIF-07-03/narrow-occupied-menu.txt) · [Undo後のメニュー](../../local/evidence/ui-fidelity/UIF-07-03/narrow-empty-after-undo.txt) · [独立照合](../../local/evidence/ui-fidelity/UIF-07-03/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-03/ctest-release.log)

図13を目視し、GrooveとLyric資料は累計3/21。メニューと見出しを修正し、空の第2小節の選択、Insert／Deleteの有効状態、Esc後のフォーカスを照合して受入とした。Delete Track(s)は原版では黒字で、MacではSegmentのトラック削除が未実装のため灰色。枠寸法と字形の差、原版の空小節メニューのキー移動とEsc後のフォーカスは保留。次は図14でInsert直後のPropertiesの配置と初期値を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-14-groove-insert.jpg)
