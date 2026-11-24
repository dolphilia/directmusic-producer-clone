# GUI-06A Marker・Muteと4トラックの再演奏

後続のR7候補では、ここで保存した上位PChannelへのRemapを演奏と書き出しに接続し、4トラックの例も再照合した。[Remapの追加検証](reconstruction-r7-mute-remap-2026-11-12.md)

2026-11-12（日本時間）。macOS arm64のRelease版を起動し、GrooveとLyricを編集済みのProjectの作業コピーでMarker／EnterとMute／Remapを照合した。合成入力は第4小節から6/8になるSegment1に消音検査用のPChannel 2・3を追加し、Segment2に往復切替の検査信号を置いた。Windows原版の別起動画面とMacの画面を、同じ4行の表示・時刻・チャンネルで対応付けた。[原版SEG-14](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md) · [原版の別起動画面](../../legacy/windows/docs/analysis/original-gui/figures/evt-75-four-tracks-reopened.jpg) · [Macの別起動画面](../../local/evidence/gui06a-marker-mute/02-reopened.png) · [合成入力の生成](../../local/evidence/gui06a-marker-mute/fixture.cpp)

| Releaseでの操作 | 照合した結果 |
| --- | --- |
| 第2小節第2拍第3 Gridの上段を右クリックして挿入し、下段をダブルクリック | 上段はMarker、下段はEnter Switch Point。別起動後も上下を選ぶと浮動PropertiesのTypeが切り替わり、Measure／Beat／Grid／Tickは両方2／2／3／0。保存した `MARK` の `play` と `vals` は各1件、4224 ticks |
| 上段でMark All→Beats。続いてルーラーで第3小節を選びMark Range→Beats | Allでは6/8の拍も追加した。Rangeでは6144、6912、7680、8448 ticksが追加され、範囲末尾9216と下段は保持した。両操作をUndoした。RangeサブメニューからEscを2回押した後は保存状態を保持した |
| PChannel 2を全体Mute、1拍だけ解除、Clearしてから第2・第4拍をクリック | 全体Muteは0〜11520 ticks、1拍解除は3840〜4608。Clear後に残した2セルの消音範囲は3840〜4608と5376〜6144 |
| PChannel 3の第2拍から6へRemapし、Clear Remapを確定してUndo | 保存レコードは3840 ticksで0起点2→5、Segment末尾11520で2→2。画面に `6` が並び、Clear RemapとUndoで表示と演奏時の通知が切り替わった |
| Add/Remove PChannelsで17を仮追加してCancel。1行送り、折りたたんで再展開 | 仮追加は `17 - 17`、次の候補は18。保存したチャンネル一覧は0起点0〜15。表示位置2〜5を別起動で復元し、PChannel 2の2つの `X` とPChannel 3の `6` を再確認した |

Markerの範囲を確定する規則はMacで採用した推定（I）。ルーラー選択の始端を含み、終端を除く。選択がなければ右クリックした小節を使う。選んだ段とMeasure／Beat／Gridにだけ作用し、1回の履歴に記録する。既存tickの重複追加を避け、読み込んだ拡張バイトと反対の段を保持する。原版の範囲操作で観測されたのは、サブメニューの表示とEscによる取消しまで。[原版の範囲メニュー](../../legacy/windows/docs/analysis/original-gui/figures/evt-51-marker-range-menu.jpg) · [Macの範囲回帰](../../tests/segment_edit_tests.cpp)

PChannel一覧は発音経路と独立して編集する。原版の保存値は0起点0〜15まで確認できる。Macでは `mutu` を昇順の32-bit整数列と推定（I）し、一覧のないトラックで最初にルートを書き込むときに一覧も保存する。認識できない `mutu` は生バイトを保持して一覧の編集を止め、`mute` の再生は続ける。Remapは現在の経路変更から次の変更またはSegment終端までを編集する。上位へのRemapは画面と保存に反映し、Macの演奏は元の経路を使う。原版で確認された上位Remapは画面と保存まで。原版でのドラッグは1回の始点と終点が記録されており、Macでは2セルへの個別クリックを照合した。連続ドラッグの操作は残る。[原版の一覧・保存値と追試項目](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#保存別起動での照合) · [SDKのMute Track仕様](https://documentation.help/DirectMusic/documentation.pdf#page=1179) · [Macのチャンネル経路](../../modules/music/src/channel.cpp)

別起動後のファイルを初回GUI保存と比較し、Project・2 Segment・Style・DLSの5ファイルが一致した。作業開始前との比較では、Segment1のGroove・Lyricと他トラックの保存値、Segment2・Style・DLSの全バイトが一致した。Projectの変更はSegment1参照のサイズと更新時刻に限られた。[独立RIFF読取とPCM照合](../../local/evidence/gui06a-marker-mute/verify.py) · [照合結果](../../local/evidence/gui06a-marker-mute/verified.json)

範囲WAVは48 kHz・360,000 frames。左chの通常Pattern→Fill→通常PatternはGroove／Lyric検証時と一致した。右chはPChannel 2の予定パルスのうちframe 120,000と168,000の2本が消えた。PChannel 3の右chパルスは、上位Remap指定中のframe 132,000から6,000 framesに残った。[範囲WAV](../../local/evidence/gui06a-marker-mute/output/Four%20Tracks.wav) · [GrooveとLyricの記録](reconstruction-gui-groove-lyric-2026-11-12.md)

別起動後のCore Audioで `Next Play Marker` を往復で確認した。往路のSegment1は50%で演奏し、3841 ticksの `Lyric B` を通知した後、保存した4224 ticksのMarkerで切り替わった。収録の発音開始から264,000 framesでSegment2のEnter（768 ticks）へ移り、先頭の低音を飛ばして `Destination entry` を表示した。復路は100%に戻し、Segment2の発音開始から288,000 framesでSegment1に切り替わった。保存したEnter（4224 ticks）に対応するPChannel 3のパルスが切替と同じフレームで始まり、Segment1は自然終了した。[演奏収録WAV](../../local/evidence/gui06a-marker-mute/output/Transitions.wav) · [Core Audio診断の時系列](../../local/evidence/gui06a-marker-mute/transitions-series.jsonl) · [SDKのSegment Timing](https://documentation.help/DirectMusic/segmenttiming.htm)

Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件成功。下位Remapと消音は既存の `transport_mutes` のPCM・MIDI検査も通過した。音響録音・聴取はR0-04に残る。4トラックの照合を受け入れ、次にHelpに基づくParameter／Segment Trigger／Script Trackを扱う。[Debug](../../local/evidence/gui06a-marker-mute/ctest-debug.log) · [Release](../../local/evidence/gui06a-marker-mute/ctest-release.log) · [ASan／UBSan](../../local/evidence/gui06a-marker-mute/ctest-asan.log) · [GUI-06Aの受入手順](../plans/original-gui-fidelity-plan.md#gui-06aの受入手順)
