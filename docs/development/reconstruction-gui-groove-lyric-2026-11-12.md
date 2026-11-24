# GUI-06A GrooveとLyricの編集・保存・再演奏

2026-11-12（日本時間）。macOS arm64のRelease版で、4/4から第4小節の6/8へ切り替わるSegmentにGroove、Lyric、Marker、Muteをまとめて追加した。GrooveとLyricを原版の操作記録に合わせて編集した。別のSegmentには拍途中のCommandを持たせ、文書切替と履歴も確認した。[原版SEG-14](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md) · [合成入力](../../local/evidence/gui06a-groove-lyric/fixture.cpp) · [最終Releaseの別起動画面](../../local/evidence/gui06a-groove-lyric/03-lyrics.png)

| Releaseでの操作 | 結果 |
| --- | --- |
| 第2小節第4拍のGrooves行を右クリックしてInsert | 小節全体が黒く選択され、Groove Level Propertiesの初期値はNone・Level 1・±0・Random。位置は2:1:0 |
| Fill・Level 3・±1・Sequential from Firstを確定し、第4拍でメニューを開き直した | `Fill (2-4) [Seq]` を表示。占有小節の先頭の有効操作はDelete。Deleteを確定し、Undoで保存済みの状態へ戻した。独立読取で `cmnd` の時刻3072、小節1、拍0、type 1、level 3、range 2、repeat 2を確認 |
| もう1本のSegmentの第2小節を選び、既存のGrooveを67から68へ変更 | 位置2:3:22、rangeの生値3、末尾 `0xa5` を保持した。保存バイト列の差はレベル1 byte。Undo後に入力と一致し、Segment1も同じ保存状態を保った |
| Lyric Aを第2拍、Bを第3拍へ挿入し、BのStart Timeを2:2:1へ移した | BのBelongs Toは拍移動分だけ変化し、2:2:0へ設定し直した。編集位置線は第3拍に残った。保存値は開始3840／3841、Belongs Toは両方3840、Timingは8／16。UTF-16LE本文は `歌詞 A` と `Lyric B` |
| Cycle LyricsでB→Aに切り替えてAだけを編集し、Undoした | Cycleの直後は文書に未保存変更がなく、編集後の保存はAの本文だけが変わった。Undoして保存すると変更前のSegmentと全バイト一致。別起動でA→Bへ切り替え、両方のPropertiesを確認した |

Grooveの新規挿入では対象トラックの拍子で小節頭を選ぶ。既存の拍途中のイベントは小節内から選び、同じ小節に複数ある場合はクリック時点以前の最後のイベント、全件が後方にある場合は最初のイベントを選ぶ。±は保存上のrangeの半分で、奇数の生値は表示値を再確定しても保持する。Repeat PatternのShuffleは5、No Repeatsは4。Custom Embellishmentの編集・演奏は原版GUIとの差として記録する。[SDKのGroove Range](https://documentation.help/DirectMusic/dmuscommandparam2.htm) · [SDKのPattern選択](https://documentation.help/DirectMusic/dmuspatternttypes.htm)

Lyricは物理時刻が属する拍で表示とCycleを行う。複数件は選択中の1件を斜体で表示し、Cycleの順は物理時刻と保存順で決まる。Start Timeの変更で拍をまたぐと、Belongs Toを新旧の拍頭の差だけ移動する。同じ拍でTickを変えるとBelongs Toを保持する。Macの表示通知は保存した物理時刻を使う。[原版のCycleと保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#保存別起動での照合)

別起動のCore Audioは48 kHzで360,000 DLS framesを生成し、7.500秒で自然終了した。再生中の診断で3841 ticksの `Lyric B` を確認した。 `transport_cues` は同じ拍の2件を48 kHzのframe 120,000と120,031で検査する。範囲WAVは通常Pattern、Fill、通常Patternの順に左chの値2,208／−2,648／885で出力し、区間は0〜96,000、96,000〜192,000、192,000〜360,000 framesだった。別起動後の無変更再保存でProjectと参照先を含む5ファイルが一致した。[範囲WAV](../../local/evidence/gui06a-groove-lyric/output/Segment1.wav) · [独立読取](../../local/evidence/gui06a-groove-lyric/verify.py) · [照合結果](../../local/evidence/gui06a-groove-lyric/verified.json) · [回帰試験](../../tests/transport_tests.cpp)

CTestはDebug／Release各141件、core ASan／UBSan 140件成功。MarkerとMuteは同じProjectの空トラックを使い、範囲操作、PChannelの一覧とRemap、4トラックの別起動・再演奏へ進む。音響録音・聴取はR0-04に残る。[次の受入条件](../plans/original-gui-fidelity-plan.md#gui-06aの受入手順)
