# UIF-05-12 別起動でBand0の一覧・格子・PChannel 1の値を復元する

## 原版の観測

O。DirectMusic Producer 5.3.0.900の `timed-94-restored-band.jpg` と `timed-95-restored-band-values.jpg` を目視した。保存済みSegment1を別プロセスで開き、Bands行のBand0をダブルクリックすると、一覧にOrgan 1、灰色のPiano 1、Roomが並ぶ。第1行は白地に点線枠。格子の右上に灰色のマーカー1、中央付近に10があり、右下のPanとVolの表示欄は空。PChannel 1のPropertiesではInstrumentがオン、Organ 1と `GM (0, 0, 16)` が表示され、Vol 92とPan R29の両方にチェックが入る。子窓を閉じるとBands行のBand0が選択された状態で親に戻ると本文にある。[原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#子ウィンドウを閉じて保存再読込) · [開いた直後の一覧](../../legacy/windows/docs/analysis/original-gui/figures/timed-94-restored-band.jpg) · [再読込後のProperties](../../legacy/windows/docs/analysis/original-gui/figures/timed-95-restored-band-values.jpg)

## macOS Release版の修正と照合

L。UIF-05-11で保存したBand StudyとSegment1のコピーを使い、macOS 15.6.1、Retina 2×、停止中の別プロセスで開いた。修正前も3行・マーカー位置とPan／Volが復元された。Bands行から直接開いた直後は第1行が青灰色、マーカー1が赤で、PanとVolが表示されていた。Segment内のBandを新たに開いたときは点線枠と灰色のマーカーで始め、行またはマーカーを選ぶと従来の選択色と読み取り値が出るようにした。Instrumentも移調も無効な行は、楽器名に加えてOct／Transを灰色にした。[修正前](../../local/evidence/ui-fidelity/UIF-05-12/baseline-band.jpg) · [Bandエディターの実装](../../apps/desktop/src/editors/BandEditor.cpp)

1280／900 ptの別プロセスでProject TreeからSegment1を開き、最大化してBands行のBand0をダブルクリックした。両幅でOrgan 1、灰色のPiano 1とそのOct／Trans、Roomの3行、第1行の点線枠、右上の1と中央付近の10、初期の読み取り値が空であることを確認した。1280 ptではマーカー1をクリックして赤に変わり、右下に `Pan R29 Vol 92` が表示された。その後Organ 1をダブルクリックした。900 ptでは第1行をクリックしてReturnでPropertiesを開いた。両幅でInstrument名とGMパッチ、Pan R29、Vol 92、両チェックを確認した。[1280 ptの一覧](../../local/evidence/ui-fidelity/UIF-05-12/main-band.jpg) · [900 ptの一覧](../../local/evidence/ui-fidelity/UIF-05-12/narrow-band.jpg) · [1280 ptのProperties](../../local/evidence/ui-fidelity/UIF-05-12/main-properties.jpg) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-05-12/narrow-properties.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-05-12/ax.json)

PropertiesとBand子窓を閉じると最大化した親に戻り、Bands行のBand0の黒い選択背景が残った。ダブルクリックで移った位置は両幅で `1:4:330`、Offset 1.714秒。親の横・縦スクロール位置は0。親からCommand-SしたSGPとPROは入力と全バイト一致した。RIFFからBandの論理2304・実2303 ticksと、PChannel 1／2／10のパッチ・フラグ・パン・音量を独立照合した。Release CTestは145件成功した。[1280 ptの復帰](../../local/evidence/ui-fidelity/UIF-05-12/main-return.jpg) · [900 ptの復帰](../../local/evidence/ui-fidelity/UIF-05-12/narrow-return.jpg) · [画素と保存値の照合](../../local/evidence/ui-fidelity/UIF-05-12/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-12/ctest-release.log)

一覧の初期表示を修正し、保存した楽器・格子・PanとVolの復元、Bands行への復帰を受入。原版画像ではOrgan 1のTransposeとPB Rangeにもチェックがある。Macの試験素材の `bins` は `0x1163` で両フラグが立っていないため、オフの表示を保持した。原版のSGPはcheckoutに含まれず、原版側の両フラグと保存値の照合は保留する。格子の陰影とマーカー位置には数ptの差があり、Macには表の下に操作ボタンとDLS Download Keys、PropertiesにDetailsタブがある。
