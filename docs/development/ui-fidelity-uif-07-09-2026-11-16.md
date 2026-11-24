# UIF-07-09 空のLyric行の右クリックメニュー

## 原版と比較入力

O。図23を目視した。217×262 pxのメニューに4本の区切り線があり、編集、Insert／Delete、Cycle Lyrics、トラック操作、Propertiesの順に並ぶ。Insertは黒字、DeleteとCycle Lyricsは灰色。Delete Track(s)は黒字。本文は、Lyric行の第2小節第2拍で右クリックすると1拍が選択されると記す。図23の画角にはTimelineが入っていない。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#lyric-の入力と表示) · [図23](../../legacy/windows/docs/analysis/original-gui/figures/evt-23-lyric-empty-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-09/original.sha256)

L・I。UIF-07-08のProject2を幅別に複製した。Segment1にはGroup 1の空のLyric Trackと、3072 clocksのGroove Fillがある。macOS 15.6.1、Retina 2×の変更前Releaseで、`2:4:338` からLyric行の第2小節第2拍を右クリックし、Esc後に1拍分の暗い選択と `2:2:0` を確認した。変更前のポップアップは別ウィンドウで、採取画像には本体のみが写った。変更前の項目数とキー案内の差は実装で確認した。[前ケースの保存値](ui-fidelity-uif-07-08-2026-11-16.md#保存値と判定) · [変更前のEsc後](../../local/evidence/ui-fidelity/UIF-07-09/baseline-escape.jpg)

## メニューと選択

I。LyricのメニューをTempoと同じ描画・配置で開き、図23の項目順、区切り、右列のキー案内、無効なPasteの矢印を揃えた。Insert／DeleteとCycle Lyricsの有効状態は既存の選択と編集条件から判定する。トラック削除が未実装のため、Delete Track(s)は無効で表示する。[メニュー実装](../../apps/desktop/src/editors/Timeline.cpp#L3161) · [Lyric行からの起動](../../apps/desktop/src/editors/Timeline.cpp#L5694)

L。1280／900 ptの別プロセスで、224×260 ptのメニューを同じ拍に表示した。Insert、Add Track(s)...、Propertiesが有効で、DeleteとCycle Lyricsは灰色。900 ptではCycle Lyricsをクリックしてもメニューが開いたままで、↓でInsertを選べた。1280 ptでは空のTempoのメニューにもCycle Temposと既存の有効項目が表示された。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-09/wide-menu-crop.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-09/narrow-menu-crop.png) · [無効なCycle Lyricsのクリック後](../../local/evidence/ui-fidelity/UIF-07-09/narrow-disabled-cycle.txt) · [Tempoの確認](../../local/evidence/ui-fidelity/UIF-07-09/wide-tempo-control.jpg)

L。両幅でEsc後に隣の拍との境界、37 ptの選択、赤い時刻線と `2:2:0`（3840 clocks、Offset `00:00:02.500`）を確認した。クリックを挟まずF11でLyric Track Propertiesを開き、閉じるとTimelineにフォーカスが戻った。900 ptでInsertを↓／Returnから起動するとLyric Propertiesが開き、`Start Time` は `2:2:0`。閉じてUndoすると未保存表示が消え、同じ拍のメニューで再びInsertが有効になった。[1280 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-09/wide-escape.jpg) · [900 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-09/narrow-escape.jpg) · [F11で開いたProperties](../../local/evidence/ui-fidelity/UIF-07-09/narrow-empty-properties.txt) · [Insertの呼び出し確認](../../local/evidence/ui-fidelity/UIF-07-09/narrow-insert-control.txt) · [Undo後のメニュー](../../local/evidence/ui-fidelity/UIF-07-09/narrow-menu-after-undo.txt)

## ファイルと判定

L・D。3プロセスは通常終了した。`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻は各入力と一致した。Segment1では `trkh` に空のLyric TrackとGroup 1を保持し、`lyrt` のイベントは0件。`cmnd` のFillも一致した。Releaseの再コンパイル・リンクに成功し、`cue_codec`、`transport_cues` を含むRelease CTest 145件がすべて成功した。[独立照合](../../local/evidence/ui-fidelity/UIF-07-09/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-09/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-09/ctest-release.log)

図23を目視し、GrooveとLyric資料は累計9/21。空の拍の選択、メニューの項目と状態、Esc後の操作を受入。Delete Track(s)の有効状態、メニューの枠寸法・字形、原版の拍選択の描画とキー操作の詳細は保留。次は図24の挿入直後のLyric Propertiesを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-24-lyric-insert.jpg)
