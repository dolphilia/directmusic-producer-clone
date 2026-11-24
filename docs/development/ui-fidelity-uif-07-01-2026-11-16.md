# UIF-07-01 Add New Tracksで4トラックを範囲選択する

## 原版と比較入力

O。図11を目視した。310×294 pxの `Segment1 - Add New Tracks` に左の17項目と右のOK、Cancelがあり、Groove、Lyric、Marker、Muteが連続して青い。原版本文は、Segment1のSequenceを折りたたみ、ルーラーの右クリックからAdd Track(s)...を開き、GrooveをクリックしてShift＋↓を3回押したと記す。確定した4トラックはGroup 1。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#4トラックの追加) · [図11](../../legacy/windows/docs/analysis/original-gui/figures/evt-11-select-four.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-01/original.sha256)

L。Tempo、TimeSig、PChannel 1／2／10のSequence、Band0を持つUIF-05-01のSegment1と、UIF-03-29のSegment2を比較用Project2に複製した。元の2本のSGPと比較入力は全バイト一致。macOS 15.6.1、Retina 2×のReleaseで親窓を1280／900 ptとし、子窓を最大化して最初のSequenceを折りたたんだ。変更前のReleaseで図11と同じ4行を選べた。Shift＋↑を押すと点線がMarkerへ移り、Muteの青い選択が残った。[Segment1の来歴](ui-fidelity-uif-05-01-2026-11-14.md#macでの修正と照合) · [比較入力の作成](../../local/evidence/ui-fidelity/UIF-07-01/prepare.cpp) · [変更前のShift＋↑](../../local/evidence/ui-fidelity/UIF-07-01/baseline-up.jpg)

## 選択と取消し

I・L。Add New TracksでShift＋↑／↓を使うと、基点と移動先の間を選択し直すよう変更した。Commandクリックで先に選んだ離れた行は保持する。既存の310×294 ptの窓、行高12 pt、右側のOKとCancelを使った。両幅で一覧の17項目が収まり、900 ptでホイールを下へ送ったあとも、全項目と4行選択が見えた。[範囲選択の実装](../../apps/desktop/src/editors/SegmentCreation.cpp#L832) · [1280 ptの4行選択](../../local/evidence/ui-fidelity/UIF-07-01/wide-down-3.jpg) · [900 ptのホイール操作後](../../local/evidence/ui-fidelity/UIF-07-01/narrow-wheel.jpg)

L。両幅でルーラーから開くとBandが初期選択。GrooveをクリックしてShift＋↓を3回押すと、1行ずつ増えて図11の4行になった。Shift＋↑でMuteが外れてMarkerに点線が移り、Shift＋↓で4行に戻った。900 ptでは基点を越えてChordmapまで伸ばし、逆向きに戻すとGrooveだけになった。1280 ptではCommandクリックで離れたBandの選択を残したままGroove側を伸縮できた。Tabで一覧からOK、Cancelへ進んだ。1280 ptではCancel、900 ptではEscで閉じ、Timelineのフォーカス、画面位置、3ファイルの内容と更新時刻を確認した。[900 ptの縮小](../../local/evidence/ui-fidelity/UIF-07-01/narrow-up.jpg) · [基点を越えた選択](../../local/evidence/ui-fidelity/UIF-07-01/narrow-cross-anchor.txt) · [離れた選択の保持](../../local/evidence/ui-fidelity/UIF-07-01/wide-disjoint-contracted.txt) · [Cancel後](../../local/evidence/ui-fidelity/UIF-07-01/wide-cancelled.txt)

## 確定・保存と別起動

L・D。再度4行を選び、1280 ptではOK、900 ptではReturnで確定した。各幅ともUndo 1回で4行が消え、Redo 1回で4行が戻った。保存・別PIDのReleaseで、Group 1のGrooves、Mute、Lyric、Markerと既存の6トラックを確認した。RIFFではGroove、Lyric、Marker、Muteの空トラックがその順で末尾に追加され、計280バイト増加した。保存したSegment1.sgpは両幅で全バイト一致し、6トラックとトラック一覧外のチャンクも入力と一致した。PROの差はSegment1のサイズと更新時刻。Segment2.sgpの内容と更新時刻は一致した。[1280 ptの確定後](../../local/evidence/ui-fidelity/UIF-07-01/wide-added.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-01/narrow-reopened.jpg) · [保存と復元の独立照合](../../local/evidence/ui-fidelity/UIF-07-01/verification.json)

L。Releaseビルドと、`segment_read`、`project_session`、`transport_cues` を含むCTest 145件が成功した。比較中のTransportの起動回数は0だった。[ビルド](../../local/evidence/ui-fidelity/UIF-07-01/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-01/ctest-release.log)

図11を目視（GrooveとLyric資料 1/21）。一覧と選択範囲、取消し、追加・保存・別起動を修正して受入。Shift＋↑での縮小はMac側で採用した操作。原版での縮小、Commandに相当する選択操作、Tab順、CancelとEscは未観測。タイトルバー、字形、青の色味と選択端の点線には差が残る。次は図12で確定直後のTimelineの表示を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-12-four-tracks.jpg)
