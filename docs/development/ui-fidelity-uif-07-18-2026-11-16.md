# UIF-07-18 同じ拍に2件あるLyricのメニュー

## 原版と比較入力

O。図40を目視した。217×262 pxのメニューには、上からCut／Copy／Paste／Select All、Insert／Delete、Cycle Lyrics、Add Track(s)...／Delete Track(s)、Propertiesの5群が並ぶ。Pasteには右矢印があり、キー表記は右揃え。灰色の項目はPasteとInsert。本文も第2小節第2拍でCycle Lyricsが有効、Insertが無効と記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#start-time-と-belongs-to同じ拍の切り替え) · [図40](../../legacy/windows/docs/analysis/original-gui/figures/evt-40-cycle-lyrics-menu.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-18/original.sha256)

L。UIF-07-17の確定版を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。停止中のSegment1の第2小節第2拍で、準備としてCycle Lyricsを一度使って2件目の `Lyric B` を選び、F11で確認した。Propertiesを閉じ、同じ位置を右クリックして図40との比較を開始した。[比較入力](ui-fidelity-uif-07-17-2026-11-16.md#保存と判定) · [比較前のLyric B](../../local/evidence/ui-fidelity/UIF-07-18/wide-b-properties.txt)

## メニューとEsc

L。1280／900 ptの両方でメニューは224×260 pt。10項目の順序、4本の区切り線、2列の配置とキー表記、Pasteの矢印を照合した。Cycle LyricsとDeleteは黒字、PasteとInsertは灰色で、アクセシビリティ上は先頭の有効項目であるDeleteにフォーカスがあった。両幅でInsertの行をクリックしてもメニューが開いたままで、挿入は起きなかった。Cut／Copy／Select All／Delete Track(s)は原版で有効、Macでは無効だった。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-18/wide-menu-crop.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-18/narrow-menu-crop.png) · [無効なInsertのクリック後](../../local/evidence/ui-fidelity/UIF-07-18/narrow-disabled-insert.txt)

L。Escで閉じると、両幅で第2拍の37 ptの暗い選択と白い斜体の `Lyric B` が残った。時刻線は右クリック位置の `2:2:420`（4260 clocks）、Offsetは `00:00:02.773`。クリックを挟まずF11を押すと `Lyric B` の開始 `2:2:1`、所属 `2:2`、At Time Stampを表示した。1280 ptの別起動ではEsc後にOption＋→／←で時刻線が1 tick進んで元に戻り、Timelineへのキー入力を確認した。[1280 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-18/wide-escape-crop.png) · [900 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-18/narrow-escape-crop.png) · [Esc直後のF11](../../local/evidence/ui-fidelity/UIF-07-18/narrow-after-escape-properties.txt) · [Timelineへ送ったキーの結果](../../local/evidence/ui-fidelity/UIF-07-18/focus-check-right.txt)

## 保存値と判定

L・D。通常終了後、幅別とキー確認用の各コピーで `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻が入力に一致した。2件の `lyrh`／`lyrn` を照合し、`歌詞 A` の開始／所属は3840／3840 clocks、Timingは8、`Lyric B` は3841／3840 clocks、Timingは16だった。Transport起動は0回。比較実行ファイルはUIF-07-17のRelease候補と全バイト一致し、現行Releaseの機械語も一致した。Release CTest 145件が成功した。[画像、キー入力とRIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-18/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-18/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-18/ctest-release.log)

図40を目視し、GrooveとLyric資料は累計18/21。メニューの順序と配置、Cycle Lyrics有効／Insert無効、Esc後の選択・フォーカス・F11とファイル保持を既存実装で受入。枠寸法と字形の差、原版で有効な4項目の差、原版のEscとキー経路は保留する。図40はメニュー部分の切り出しで、本文はCycle Lyrics選択後の結果を記録している。対象メニューでCycle Lyricsを実行した結果は次の図41で照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-41-lyric-cycle.jpg)
