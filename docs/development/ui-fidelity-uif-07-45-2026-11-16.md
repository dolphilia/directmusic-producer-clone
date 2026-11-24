# UIF-07-45 PChannel 17の仮追加をCancelで取り消す

## 原版と比較入力

O。図70を目視した。1280×752 px、96 DPI。仮追加した17をCancelで取り消すと、Muteの4行はPChannel 2〜5のままで、上の行に第2小節第2・第4拍の `X`、その下の行に第2拍からの `6` が見える。時刻線はx=481、Offsetは `00:00:02.746`。操作記録の保存結果では `mutu` が0起点の0〜15を保持した。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-marker-mute.md#remap-と-pchannel-一覧) · [図70](../../legacy/windows/docs/analysis/original-gui/figures/evt-70-pchannel-17-cancel.jpg) · [原版の拡大](../../local/evidence/ui-fidelity/UIF-07-45/original-cancelled-crop.png)

## Cancel直後と同じ窓の開き直し

L。UIF-07-44のProject2と表示設定を幅別に複製した。1280 ptと900 ptの両方で、PChannel 3の `6` のセルからダイアログを開き、`Add >>` を1回クリックした。候補18と末尾の青い `17 - 17` を確認し、続けて `Cancel` をマウスで押した。両幅でTimelineへフォーカスが戻り、PChannel 2〜5、専用スクロール、`X` と `6`、時刻線とOffset 2.746秒を保持した。Option＋左右で4219→4220→4219 clocksと移動した。同じプロセスでダイアログを開き直すと、候補17の選択、一覧の先頭表示、スクロール後の末尾 `16 - 16` が戻った。枠とレールの濃淡、字形、選択したセル始点の線には原版との差が残る。今回の取消しは既存のReleaseで受け入れた。[比較入力](ui-fidelity-uif-07-44-2026-11-16.md#取消しと保存値) · [1280 ptのCancel直後](../../local/evidence/ui-fidelity/UIF-07-45/wide-cancelled-crop.png) · [900 ptのCancel直後](../../local/evidence/ui-fidelity/UIF-07-45/narrow-cancelled-crop.png) · [900 ptのフォーカス](../../local/evidence/ui-fidelity/UIF-07-45/narrow-cancelled.txt) · [同じ窓を開き直した後の末尾](../../local/evidence/ui-fidelity/UIF-07-45/narrow-reopen-bottom.txt)

## 保存値と別起動

L・D。明示保存する前は、3ファイルの内容・更新時刻が入力と一致した。その後に両幅でCommand＋Sを押してSegment1を保存し、終了時の確認でProjectも保存した。Segment1の記録内容は全バイト一致し、更新時刻が進んだ。Project2ではSegment1の参照時刻に対応する `filh` の8バイト欄だけが変わり、Segment2の内容と更新時刻を保持した。RIFFでMuteの2区間、3840 clocksからのPChannel 3の宛先6、一覧1〜16を照合した。Originalへ戻すレコードは各素材のSegment末尾にあり、原版資料では48384、Macの比較入力では61440 clocks。別プロセスでPChannel 2〜5と `X`・`6`、ダイアログ候補17と末尾16を再確認した。Releaseの現在のビルドを確認し、CTest 145件が成功した。[保存前と保存後、RIFFの照合](../../local/evidence/ui-fidelity/UIF-07-45/verification.json) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-45/narrow-reopened-crop.png) · [別起動の一覧末尾](../../local/evidence/ui-fidelity/UIF-07-45/narrow-reloaded-bottom.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-45/ctest-release.log)

図70を目視し、MarkerとMute資料は累計24/27。次は図75に沿って、保存したProject2を別起動で開いた直後の4トラックと時刻線を照合する。[資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-75-four-tracks-reopened.jpg)
