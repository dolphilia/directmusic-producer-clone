# UIF-07-20 保存・別起動後のLyric Properties

## 原版と比較入力

O。図77の391×200 px（96 DPI）のLyric Propertiesを目視した。文字欄に `歌詞 A`、Start Timeに `2:2:0`、Belongs Toに `2:2`、TimingにBefore Time Stampの選択が見える。At Time Stampの行は下端にかかる。本文はSegment1を保存して通常終了し、別プロセスで同じProject2を開いてF11で照合した手順を記録している。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の保存・別起動記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#保存別起動での照合) · [図77](../../legacy/windows/docs/analysis/original-gui/figures/evt-77-lyric-japanese-reopened.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-20/original.sha256)

L。UIF-07-19で保持したProject2を幅別に複製し、macOS 15.6.1、Retina 2×のReleaseで開いた。停止中のSegment1で第2小節第2拍を選び、F11で既存値を確認した。Propertiesを閉じてCmd＋SでSegment1を保存。Cmd＋Qで表示された確認ではSaveを選び、Project2の参照情報も保存した。プロセス終了後に3ファイルの複製を採取し、同じProject2を新しいプロセスで開いた。[比較入力](ui-fidelity-uif-07-19-2026-11-16.md#保存値と判定) · [保存前のProperties](../../local/evidence/ui-fidelity/UIF-07-20/wide-before-save-properties.jpg) · [終了時の確認](../../local/evidence/ui-fidelity/UIF-07-20/wide-quit-prompt.txt)

## 再表示とフォーカス

L。1280／900 ptの両幅で第2拍を選んでF11を押すと、`歌詞 A`、開始 `2:2:0`、所属 `2:2`、Before Time Stampが戻った。391×200 ptの窓で文字欄と5つの時刻欄、選択中のラジオボタンが読めた。原版の文字欄・開始欄・所属欄・Timing枠の上辺の濃線はy=69／106／128／158 px、Macではy=67／104／126／156 pt。両幅でAt Time Stampの行が図77と同じく下端にかかり、Before Time Stampは全体が見えた。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-20/wide-reopened-properties-1x.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-20/narrow-reopened-properties-1x.png) · [別起動の値](../../local/evidence/ui-fidelity/UIF-07-20/narrow-reopened-properties.txt)

L。LyricタブからTabで文字欄にフォーカスが移った。1280 ptでは閉じるボタン、900 ptではCmd＋Wで閉じ、Timelineにフォーカスが戻った。第2拍の選択と時刻線 `2:2:440`、Offset `00:00:02.786` を保持した。[900 ptのTab入力](../../local/evidence/ui-fidelity/UIF-07-20/narrow-tab-focus.txt) · [閉じた後のTimeline](../../local/evidence/ui-fidelity/UIF-07-20/narrow-closed.txt)

## 保存値と判定

L・D。両幅でCmd＋S後のSegment1.sgpは更新時刻が変わり、内容は入力と全バイト一致した。2件の `lyrh`／`lyrn` は、`歌詞 A` が開始／所属3840／3840 clocks・Timing 8、`Lyric B` が3841／3840 clocks・Timing 16。Grooveの `cmnd` と他のトラックを保持した。Project2.proの差分はSegment1の参照更新時刻のみで、Segment2.sgpは内容と更新時刻が一致した。3ファイルとも別起動後の内容と更新時刻は保存直後と一致した。[画像とRIFFの独立照合](../../local/evidence/ui-fidelity/UIF-07-20/verification.json)

L。比較アプリはUIF-07-19の候補と全バイト一致し、現行Releaseと機械語が一致した。4プロセスとも正常終了し、Transportの起動は0回。Release CTest 145件が成功した。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-20/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-20/ctest-release.log)

図77を目視し、GrooveとLyric資料は累計20/21。既存実装の保存・別起動、文字と時刻、Timingの復元、両幅の配置・フォーカスとファイル保持を受入。タイトルバー・字形・ラジオの細部と原版のキー操作順は保留。原版の保存値は調査記録と照合した。次は図80で、Lyric Propertiesを開いたままGroovesを選んだときの切替を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-80-reopened-groove-properties.jpg)
