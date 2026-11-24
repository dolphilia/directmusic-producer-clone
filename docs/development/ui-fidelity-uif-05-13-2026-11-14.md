# UIF-05-13 別起動した親SegmentのRoomと打楽器鍵盤

## 原版の観測

O。DirectMusic Producer 5.3.0.900の `timed-98-room-in-parent.jpg` を目視した。別プロセスでBand0を開いて閉じ、Band0以降の位置で第10パートを展開した状態。楽器欄は `Room`。鍵盤には白鍵側の淡い黄色、黒鍵側の黒地と白字、等幅の打楽器名が見える。上端の `Hi Agogo` から `Low Timba…`、`Hi Timbal…`、`Low Conga` と続き、`C5: Hi Bo…` の行に青いノートがある。PChannel 1には `Orga...` と通常の鍵盤があり、PBend／Expressionも展開済み。第2パートは折りたたまれている。停止時のOffsetは1.706秒。[原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#子ウィンドウを閉じて保存再読込) · [原版の画面](../../legacy/windows/docs/analysis/original-gui/figures/timed-98-room-in-parent.jpg)

## macOS Release版の修正と照合

L。UIF-05-12で保存したBand StudyとSegment1のコピーを使用した。macOS 15.6.1、Retina 2×、停止中。修正前の別プロセスでも、Bands行からBand0を開いて閉じると最大化した親に戻り、第10パートの展開でRoomと打楽器鍵盤を表示した。鍵名は比例幅で、`High Agogo`、`High Timbale`、`Hi Bongo` という表記。白鍵は白く、ロールの黒鍵行はピアノと同じ薄紫だった。[修正前の画面](../../local/evidence/ui-fidelity/UIF-05-13/baseline-room.jpg)

Timelineの打楽器鍵盤を等幅にし、原版で読める `Hi Agogo`、`Hi Timbale`、`Vibra-slap` の表記を採用した。Cの行にオクターブを付け、長い鍵名は鍵盤の右端で切る。白鍵を薄いクリーム色、ロールの黒鍵行を淡い灰色にした。音名の共通表を使うMetronome Optionsの表示と、MIDIノート番号・試聴・保存の処理は既存の経路を使う。[Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp)

1280／900 ptの別プロセスで親Segmentを開き、Bands行のBand0をダブルクリックしてから子窓を閉じ、第10パートを展開した。RoomとOrgan 1、PBend／Expressionの展開と第2パートの折りたたみを両幅で確認した。比較では展開時の上端MIDI 72からスクロールボタンで5音下げ、原版と同じHi Agogo（67）を上端にした。黒鍵の白字、白鍵のクリーム色、ロールの灰色、`C5: Hi Bongo` と同じ行に青いノートが並ぶことを目視し、配色とノート位置を画像の画素で独立照合した。[1280 ptの画面](../../local/evidence/ui-fidelity/UIF-05-13/main-matched.jpg) · [900 ptの画面](../../local/evidence/ui-fidelity/UIF-05-13/narrow-matched.jpg) · [900 ptの鍵盤拡大](../../local/evidence/ui-fidelity/UIF-05-13/narrow-room-detail.png)

両幅で位置線をBand0より前の468 ticks（1:1:468、0.304秒）へ移すと両パートの楽器欄が `No Instrument` になり、PChannel 10の打楽器鍵盤は同じ音域を保った。2634 ticks（1:4:330、1.714秒）へ戻すとRoomとOrgan 1が再表示された。親からCommand-SしたSGPとPROは入力と全バイト一致。RIFFを独立に読み、Bandの論理2304・実2303 ticks、Roomのパッチ `0x80000008`、3チャンネルのパッチ・フラグ・パン・音量を確認した。Release CTestは145件成功した。[Band0の前](../../local/evidence/ui-fidelity/UIF-05-13/main-before.jpg) · [戻した画面](../../local/evidence/ui-fidelity/UIF-05-13/narrow-restored.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-13/ax.json) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-13/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-13/ctest-release.log)

親の楽器表示と打楽器鍵盤の外観を修正して受入。Macでは原版より横倍率が大きく、`Organ 1` と `C5: Hi Bongo` は全名が収まる。初回展開の音域は試験素材に保存されていた表示設定を使った。原版画像は展開後の静止画で、展開直後の音域の決め方は未観測。今回は停止中の表示と無変更保存を照合した。
