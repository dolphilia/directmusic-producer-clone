# UIF-07-22 空のMarker上段の右クリックメニュー

## 原版と比較入力

O。図42を目視した。218×359 pxのメニューに14項目が6群で並ぶ。Cut／Copy／Paste／Select All、Delete、Cycle Markersは灰色。Insert Marker、Mark All／Mark Range／Unmark All／Unmark Range、Add Track(s)...／Delete Track(s)、Propertiesは黒字。Pasteと4つの範囲操作には右矢印がある。本文は第2小節第2拍第3 Gridの上段を右クリックしたと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#marker-と-enter-switch-point-の上下段) · [図42](../../legacy/windows/docs/analysis/original-gui/figures/evt-42-marker-empty-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-22/original.sha256)

I・L。UIF-07-21で保持したProject2を比較用に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。変更前は独立したJUCEポップアップで、共通編集項目、ショートカット列、区切りの一部がなかった。変更前の親窓の採取にはポップアップ本体が写らず、項目構成は変更前のコードから照合した。変更前も上段を右クリックしてEscを押すと `2:2:384` に留まった。[比較入力](ui-fidelity-uif-07-21-2026-11-16.md#保存値と判定) · [変更前のEsc後](../../local/evidence/ui-fidelity/UIF-07-22/baseline-escape.txt)

## メニューと上下段

I・L。Markerメニューを共通の描画に変更し、右クリック位置を基準に親窓内へ表示するようにした。1280／900 ptで218×357 pt。14項目の順序、5本の区切り、ショートカット列と矢印を照合した。Insert Markerは有効、DeleteとCycle Markersは無効。900 ptでは灰色のCycle Markersをクリックしてもメニューが開いたままだった。原版で有効な `Delete Track(s)` は、MacのMarkerからトラック削除を実行する経路がないため無効で表示した。[メニュー実装](../../apps/desktop/src/editors/Timeline.cpp#L3292) · [1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-22/wide-menu-crop.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-22/narrow-menu-crop.png) · [無効項目をクリックした後](../../local/evidence/ui-fidelity/UIF-07-22/narrow-disabled-cycle.txt)

L。22 ptの行に拍線より淡いGrid線が続き、900 ptの同じ横位置で上段は `Insert Marker`、下段は `Insert Enter Switch Point` になった。両幅で親メニューからEscを押すとMarker行の選択と `2:2:384`（4224 clocks）、Offset `00:00:02.750` を保持した。Option＋→／←でTimelineの時刻線が1 tick進んで元に戻った。[原版のMarker行](../../local/evidence/ui-fidelity/UIF-07-22/reference-marker-row.png) · [900 ptのEsc後の行](../../local/evidence/ui-fidelity/UIF-07-22/narrow-marker-track-crop.png) · [下段のメニュー](../../local/evidence/ui-fidelity/UIF-07-22/narrow-lower-menu.txt) · [Esc後のキー入力](../../local/evidence/ui-fidelity/UIF-07-22/narrow-right.txt)

L。1280 ptでは↓と→でMark Rangeを開き、Measures／Beats／Gridsの順序を確認した。←で親メニューに戻り、Escで閉じられた。サブメニューから直接Escを押すと親も閉じた。原版の段階的なEscは既存Markerを選んだ図51の手順に記録されているため、そのケースへ引き継ぐ。[サブメニューの状態](../../local/evidence/ui-fidelity/UIF-07-22/wide-mark-range.txt) · [←で戻った状態](../../local/evidence/ui-fidelity/UIF-07-22/wide-submenu-left.txt) · [サブメニューからEscを押した後](../../local/evidence/ui-fidelity/UIF-07-22/wide-submenu-direct-esc.txt)

## 保存値と判定

L・D。通常終了後、変更前と修正後の全コピーで `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻が入力に一致した。Group 1の `LIST:MARK` は空で、2件のLyricと他トラックも保持した。Transport起動は0回。Releaseをコンパイル・リンクし、`cue_codec` と `transport_cues` を含むCTest 145件が成功した。[画像・キー入力・RIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-22/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-22/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-22/ctest-release.log)

図42を目視し、MarkerとMute資料は累計1/27。14項目の配置、対象Gridと上下段の入口、Insert Marker／Cycle Markersの状態、親メニューからのEscとフォーカスを修正して受入。Delete Track(s)の有効状態、枠の高さ・字形・矢印の差、サブメニューの段階的なEscは保留。次は図43を使い、上段からInsert Markerを選んだ直後のPropertiesを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-43-marker-insert.jpg)
