# UIF-05-11 楽器メニューから開いたBand0を閉じて親Segmentに戻る

## 原版の観測

O。DirectMusic Producer 5.3.0.900の `timed-88-band-child-closed.jpg` を目視した。楽器メニューから開いたBand0を右上の閉じるボタンで閉じると、最大化したSegment1に戻る。第1パートの白鍵とピアノロールの白鍵行は淡黄色で、楽器欄は `Orga...`。Bands行ではBand0が黒字で、選択の黒い背景が外れている。PBendとExpressionは展開されたままで、赤い位置線があり、Elapsedは0、Offsetは1.706秒。記録には親でCtrl+Sしたことと、Bands行から直接開いた場合はBand0の選択に戻ることもある。[原版の操作](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#子ウィンドウを閉じて保存再読込) · [親に戻った画面](../../legacy/windows/docs/analysis/original-gui/figures/timed-88-band-child-closed.jpg)

## macOS Release版の修正と照合

L。UIF-05-10で保存したBand StudyとSegment1のコピーを使用した。macOS 15.6.1、Retina 2×、停止中、標準の2段ツールバー、親子窓とも最大化。修正前も楽器メニューから開いたBand0を閉じると、PChannel 1のピアノロールが淡黄色になり、Bands行の黒い背景が外れた。左の白鍵には白色が残っていた。既存のPart選択色を鍵盤の白鍵にも使い、黒鍵と鍵盤押下時の表示を維持するようにした。[修正前の復帰](../../local/evidence/ui-fidelity/UIF-05-11/baseline-return.jpg) · [Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp)

1280／900 ptで、Bands行の第4拍のBand0を選択してからPChannel 1の楽器メニューを開いた。1280 ptはOpen Band Editorをクリック、900 ptは下矢印とReturnで選択した。閉じるボタンで最大化した親へ戻り、Organ 1、白鍵とロールの淡黄色、Band0の黒字、PBendとExpressionの展開を確認した。両幅で赤い位置線はRetina画像のx=884〜885 px、編集位置は2627 ticks（1:4:323）、Offsetは1.710秒、縦横スクロール位置は0のまま。1280 ptでBands行のBand0を直接ダブルクリックした場合は、閉じた後もその拍の黒い選択背景を保持した。[1280 ptの復帰](../../local/evidence/ui-fidelity/UIF-05-11/main-return.jpg) · [900 ptの復帰](../../local/evidence/ui-fidelity/UIF-05-11/narrow-return.jpg) · [Bands行から開いた場合](../../local/evidence/ui-fidelity/UIF-05-11/main-bands-return.jpg)

両幅で親からCommand-SしたSGPは入力と全バイト一致。3組のPROとSGPも入力時のSHA-256と一致した。RIFFからBandの論理2304・実2303 ticksと、Organ 1、未割当のPiano 1、Roomの各レコードを独立に照合した。Release CTestは145件成功。[操作記録](../../local/evidence/ui-fidelity/UIF-05-11/ax.json) · [画素と保存値の独立照合](../../local/evidence/ui-fidelity/UIF-05-11/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-11/ctest-release.log)

選択と表示、位置の保持、親からの保存を修正して受入。Macの楽器欄は `Organ 1` の全名が収まる。原版とのOffset差は4 msで、横倍率とクリック位置が異なる。今回の検証は停止中の操作に限った。
