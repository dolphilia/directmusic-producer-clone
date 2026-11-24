# UIF-07-08 イベントがある第2小節の右クリックメニュー

## 原版と比較入力

O。図21を目視した。226×284 pxのメニューでInsertは灰色、Deleteは黒字で、右列にInsとDelがある。本文は、第2小節の第4拍で右クリックし、Escで閉じても既存の `Fill (2-4) [Seq]` が維持されたと記す。図ではCut／Copy／Select All／Delete Track(s)も黒字。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#groove-level-と繰り返し) · [図21](../../legacy/windows/docs/analysis/original-gui/figures/evt-21-groove-occupied-measure.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-08/original.sha256)

L。UIF-07-07の各幅のProject2を複製し、macOS 15.6.1、Retina 2×の同じReleaseを使った。第2小節先頭から21 pt右を選んだ画面を採取し、その小節の第4拍を右クリックした。[比較入力と保存値](ui-fidelity-uif-07-07-2026-11-16.md#保存値と別起動) · [1280 ptの右クリック前](../../local/evidence/ui-fidelity/UIF-07-08/wide-before.jpg)

## メニュー・Esc・選択

L。1280／900 ptの両方でメニューは224×282 pt。Insertは灰色、Deleteは黒字で、最初の有効項目として読み上げられた。900 ptでは灰色のInsertの行をクリックしてもメニューは開いたまま。続けて↓を押すとDeleteが青く強調され、↑で末尾のPropertiesに移った。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-08/wide-menu-crop.png) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-07-08/narrow-menu-crop.png) · [無効なInsertのクリック後](../../local/evidence/ui-fidelity/UIF-07-08/narrow-disabled-insert.txt) · [↓でのDeleteの強調](../../local/evidence/ui-fidelity/UIF-07-08/narrow-menu-down.jpg)

L。両幅でEsc後に150 ptの暗い小節選択と白字の `Fill (2-4) [Seq]` が維持された。Macの時刻線は右クリック位置の `2:4:338`、Offsetは `00:00:03.767`。Escの後にクリックを挟まずI／Oで横ズームし、150 ptへ戻した。続けてF11を押すと選択中のGroove Level Propertiesが開き、Fill、Level 3、±1、Sequential from Firstを表示した。[1280 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-08/wide-escape.jpg) · [900 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-08/narrow-escape.jpg) · [900 ptの横ズーム](../../local/evidence/ui-fidelity/UIF-07-08/narrow-zoom-in.jpg) · [F11で開いたProperties](../../local/evidence/ui-fidelity/UIF-07-08/narrow-properties.txt)

## 保存値と判定

L・D。通常終了後、`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容・更新時刻は両幅とも入力と一致した。`cmnd` は3072 clocksのFill、Level 3、範囲2、繰り返し2を保持した。比較アプリの実行ファイルはUIF-07-07の候補と全バイト一致し、現行Releaseビルドの機械語も一致した。`command_codec`、`transport_cues` を含むRelease CTest 145件が成功した。[画面とファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-08/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-08/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-08/ctest-release.log)

図21を目視し、GrooveとLyric資料は累計8/21。InsertとDeleteの有効状態、Esc後の選択・フォーカスとファイル保持は既存実装を受入。原版で黒字のCut／Copy／Select All／Delete Track(s)はMacで無効。この図と本文からは原版での複数小節の選択やクリップボード操作、トラック削除の結果を確認できないため、対応を保留する。枠寸法・字形の差と原版のキー移動順も保留。次は図23の空のLyric行を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-23-lyric-empty-menu.jpg)
