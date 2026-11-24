# UIF-07-21 別起動後のLyric PropertiesからGroove Level Propertiesへの切替

## 原版と比較入力

O。図80の391×200 px（96 DPI）の窓を目視した。GrooveタブのEmbellishmentではFillが青く選択され、Groove Levelは3、範囲は±1、Noneはオフ、Repeat PatternはSequential from First。Custom Embellishmentの入力欄は無効。本文では保存後の別プロセスでLyricをF11で開き、同じ窓を表示したままGroovesを選ぶと、この状態に切り替わったと記す。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の保存・別起動記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#保存別起動での照合) · [図80](../../legacy/windows/docs/analysis/original-gui/figures/evt-80-reopened-groove-properties.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-21/original.sha256)

L。UIF-07-20で保存したProject2を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで別プロセスから開いた。停止中のSegment1で第2小節第2拍を選び、F11で `歌詞 A`、開始 `2:2:0`、所属 `2:2`、Before Time Stampを確認した。[比較入力](ui-fidelity-uif-07-20-2026-11-16.md#保存値と判定) · [切替前のLyric Properties](../../local/evidence/ui-fidelity/UIF-07-21/narrow-lyric.jpg)

## 窓の切替とフォーカス

I・L。1280／900 ptの両方で、浮動Properties窓を開いたままTimelineの第2小節のGroovesをクリックした。Timelineが入力を受け取り、窓の内容とタイトルがGroove Level Propertiesへ切り替わった。タイトルバーをクリックして窓をアクティブにすると、Fill、3、±1、Sequential from Firstを確認できた。1280 ptでは開いたままLyricに戻ることも確認した。実装上は選択更新の際に同じ `PropertiesWindow` の表示とタイトルを更新する。[選択直後のTimeline](../../local/evidence/ui-fidelity/UIF-07-21/wide-groove-selected.txt) · [1280 ptのGroove値](../../local/evidence/ui-fidelity/UIF-07-21/wide-groove.txt) · [900 ptのGroove値](../../local/evidence/ui-fidelity/UIF-07-21/narrow-groove.txt) · [窓の更新処理](../../apps/desktop/src/Main.cpp#L2523)

L。Macの窓は両幅とも391×200 pt。2つの上段枠の水平線は原版と同じく窓上端から76論理単位。Fillの青い選択は原版y=96〜106 px、Mac y=95〜105 pt。レベル欄とRepeat Pattern欄の濃い上縁は原版より2 pt上で、保存された値とドロップダウンが収まった。リストのCustomは原版で黒字、Macで灰色だった。[1280 ptの実画面](../../local/evidence/ui-fidelity/UIF-07-21/wide-groove-1x.png) · [900 ptの実画面](../../local/evidence/ui-fidelity/UIF-07-21/narrow-groove-1x.png)

L。レベル欄にフォーカスを置き、Tabで範囲、次のTabでNoneへ移ることを両幅で確認した。1280 ptは閉じるボタン、900 ptはCmd＋Wで閉じ、Timelineにフォーカスが戻った。第2小節の選択と `Fill (2-4) [Seq]`、時刻線 `2:1:532` を保持した。[範囲欄へのTab](../../local/evidence/ui-fidelity/UIF-07-21/narrow-groove-number-tab.jpg) · [Noneのフォーカス](../../local/evidence/ui-fidelity/UIF-07-21/narrow-groove-tab.txt) · [閉じた後のTimeline](../../local/evidence/ui-fidelity/UIF-07-21/narrow-closed.txt)

## 保存値と判定

L・D。通常終了後、両幅の `Project2.pro`、`Segment1.sgp`、`Segment2.sgp` は保存済み入力と内容・更新時刻が一致した。Group 1の `cmnd` には3072 clocksの1件があり、コマンド1、Level 3、範囲2、繰り返し2を保持した。`lyrh`／`lyrn` は `歌詞 A` が開始／所属3840／3840 clocks・Timing 8、`Lyric B` が3841／3840 clocks・Timing 16。比較アプリはUIF-07-20と全バイト一致し、現行Releaseと機械語が一致した。Transport起動は0回で、Release CTest 145件が成功した。[画像・キー入力・RIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-21/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-21/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-21/ctest-release.log)

図80を目視し、GrooveとLyric資料は21/21点の照合を終えた。窓の切替、値と配置、両幅のフォーカス、3ファイルの保持を既存実装で受入。Customの有効状態、タイトルバー・字形と原版のキー順は保留。次はMarkerとMute資料の図42を使い、空のMarker上段のメニューを照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-42-marker-empty-menu.jpg)
