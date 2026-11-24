# UIF-07-12 Propertiesを閉じた直後のLyricラベル

## 原版と比較入力

O。図28を目視した。1280×752 pxの画面で、Lyricラベルは第2小節第2拍の先頭付近から白字で表示される。拍はx=463からx=500。暗い背景はx=464〜507で、ラベルと末尾の `A` に合わせて第3拍へ伸び、x=500の拍線が下方に見える。日本語部分の字形は入力欄と異なる。選択外の行は淡黄から白へ変化し、x=483の時刻線は選択内で青緑、外では赤。Offsetは `00:00:02.773`。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#lyric-の入力と表示) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/evt-28-lyric-first-label.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-12/original-lyric-crop.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-12/original.sha256)

L。UIF-07-11の保存版をmacOS 15.6.1、Retina 2×の幅別コピーに使用した。第1小節は150 ptの4/4、Segment1の子窓は最大化、再生は停止。変更前の1280 ptでは、第2拍内をクリックしてF11でPropertiesを開き、閉じると白い `歌詞 A` と一拍の黒い選択が残った。時刻線はクリック位置から拍頭に移り、Offsetは `00:00:02.500`。選択外は単色の淡黄色だった。[前ケースの保存値](ui-fidelity-uif-07-11-2026-11-16.md#保存別起動と判定) · [変更前の拡大](../../local/evidence/ui-fidelity/UIF-07-12/baseline-closed-crop.png)

## ラベルと選択

I・L。イベントのあるLyric行に淡黄から白、選択内に濃紺から黒の濃淡を付けた。拍頭の1 pt右から既存のTimeSig・Grooves用のセリフ体で表示し、保存されている日本語を描いた。拍が文字より狭い場合はラベルと選択背景を伸ばし、次のラベルやSegment・表示の端でクリップする。同じ拍のイベント選択とクリックした時刻を分け、黒い選択の内側だけ時刻線を青緑にした。[ラベルと選択の描画](../../apps/desktop/src/editors/Timeline.cpp#L5052) · [選択とクリック時刻](../../apps/desktop/src/editors/Timeline.cpp#L5682)

L。両幅で第2拍の先頭から20 pt右をクリックし、Propertiesを開いて閉じた。Macの選択はx=459〜495の37 pt、時刻線はx=479の `2:2:420`（4260 clocks）、Offsetは `00:00:02.773`。白い `歌詞 A` は末尾まで表示された。ルーラーの同じ横位置をクリックすると背景の選択が消えて文字が黒くなり、歌詞行を選び直すと白に戻った。両幅とも閉じた後にTimelineへフォーカスが戻り、F11で `歌詞 A`、Start Time `2:2:0`、Belongs To `2:2`、Before Time Stampを再確認した。[1280 ptの選択](../../local/evidence/ui-fidelity/UIF-07-12/wide-closed-crop.png) · [900 ptの選択](../../local/evidence/ui-fidelity/UIF-07-12/narrow-closed-crop.png) · [選択解除](../../local/evidence/ui-fidelity/UIF-07-12/narrow-deselected-crop.png) · [再選択とF11](../../local/evidence/ui-fidelity/UIF-07-12/narrow-reopened-properties.txt)

L。1280 ptで縮小ボタンを2回押すと、24 ptに縮んだ拍からラベルが次の空の拍へ伸びた。拍線と末尾の `A` が見え、背景は37 pt。拡大ボタンで元の表示に戻した。900 ptでは第3拍の右クリックでInsertが有効になり、Esc後は空の拍の先頭 `2:3:0` を維持した。共有の描画経路を通るGroovesも第2小節全体の選択とクリック時刻 `2:1:430` を維持した。[縮小時のラベル](../../local/evidence/ui-fidelity/UIF-07-12/wide-zoom-out-crop.png) · [元の拡大率](../../local/evidence/ui-fidelity/UIF-07-12/wide-restored-zoom.jpg) · [隣の空の拍](../../local/evidence/ui-fidelity/UIF-07-12/narrow-adjacent-empty.txt) · [Groovesの確認](../../local/evidence/ui-fidelity/UIF-07-12/wide-groove-control.jpg)

## ファイルと判定

L・D。1280 ptの別PIDでProjectを再起動すると、時刻線は `2:2:420` に復元された。第2拍を選んでF11を押し、歌詞と時刻・Timingを照合した。全プロセスは通常終了し、`Project2.pro`、`Segment1.sgp`、`Segment2.sgp` の内容と更新時刻はそれぞれの比較入力と一致。保存したLyricは開始・所属3840 clocks、Timing 8、UTF-16LEの `歌詞 A` を保持した。Releaseの再コンパイル・リンク、`cue_codec`、`transport_cues` を含むCTest 145件が成功した。比較中のTransport起動は0回だった。[別起動のProperties](../../local/evidence/ui-fidelity/UIF-07-12/wide-restart-properties.txt) · [画像とファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-12/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-12/ctest-release.log)

図28を目視し、GrooveとLyric資料は累計12/21。ラベル、選択と時刻線、閉じた後の操作を受入。日本語部分の字形の差が残り、暗い背景の幅は原版44 px、Macの通常倍率で37 pt。原版で時刻線がその位置に移った入力順は保留。次は図33で第2の歌詞のStart TimeとBelongs Toを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-33-lyric-logical-beat-two.jpg)
