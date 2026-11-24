# UIF-06-41 Variation変更を保存せずProjectを閉じる

## 原版の図と入力

O。図36〜38を個別に目視した。図36はSSBird.sgpを名指しする確認で、Yes、Yes All、No、No All、Cancelの順。開いた背後には13の第3・4小節のMod Wheel曲線と第5小節のマーカーが見える。本文ではNoを選び、保存済みVariation 2のSGPと全バイト一致した。図37のViewではProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目にチェックがあり、Wave/MIDI Export Toolbarはオフ。図38はProjectを閉じたままアプリが開いており、Treeと作業領域は空。本文と3図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。参照先の原版SGPと終了時のウィンドウ記録は手元と調査2コミットで未取得。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#別プロセスでの復元と-part-タブ下部) · [図36](../../legacy/windows/docs/analysis/original-gui/figures/patcc-36-close-prompt.jpg) · [図37](../../legacy/windows/docs/analysis/original-gui/figures/patcc-37-compact-view.jpg) · [図38](../../legacy/windows/docs/analysis/original-gui/figures/patcc-38-final.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-41/reference.sha256)

D。UIF-06-40のFarmGameProjectを両幅に複製し、同ケースで保存したVariation 2のSSBird.sgpを組み合わせた。各コピーはPRO・SGPと他20文書の計22ファイル。試験用のView設定は同ケースの収録ツールバーがオフの状態を引き継いだ。[保存済みVariation 2の来歴](ui-fidelity-uif-06-40-2026-11-15.md) · [1280 ptの初期ファイル](../../local/evidence/ui-fidelity/UIF-06-41/wide-initial-files.json) · [900 ptの初期ファイル](../../local/evidence/ui-fidelity/UIF-06-41/narrow-initial-files.json)

## macOS Release版での照合

L。1280／900 ptでSSBirdを開き、13の1をダブルクリックした。追加曲線2本と第5小節のマーカーが表示され、Treeで `SSBird.sgp *` になった。File > Close Project FarmGameProjectから、原版と同じファイル名入りの文言と5ボタンの順、初期フォーカスYesを確認した。1280 ptではCancelをクリックし、900 ptではEscを押して編集画面に戻った。Variation 1の選択とフォーカス、CCの展開、追加曲線・マーカー、未保存の印を保持した。[保存確認の画像](../../local/evidence/ui-fidelity/UIF-06-41/wide-first-prompt.jpg) · [確認の文言とボタン](../../local/evidence/ui-fidelity/UIF-06-41/wide-first-prompt.txt) · [1280 ptの取消し後](../../local/evidence/ui-fidelity/UIF-06-41/wide-cancelled-pt.jpg) · [900 ptの取消し後](../../local/evidence/ui-fidelity/UIF-06-41/narrow-cancelled-pt.jpg)

L。Close Projectをもう一度開き、1280 ptではNoをクリックし、900 ptではTabを2回押してNoに移りReturnで確定した。アプリは開いたままで、空のProject Treeと作業領域、空のPrimary Segment、無効なPlayとRecord MIDIを確認した。Viewは原版と同じ4項目だけがオンで、Wave/MIDI Export Toolbarはオフ。macOSではダイアログのタイトルバーとボタン列の寸法が異なり、Viewで無効なPropertiesの下にZoom In、Zoom Out、Transportがある。[900 ptのNoへのフォーカス](../../local/evidence/ui-fidelity/UIF-06-41/narrow-keyboard-no.txt) · [1280 ptのView](../../local/evidence/ui-fidelity/UIF-06-41/wide-view-pt.jpg) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-06-41/narrow-view-pt.jpg) · [900 ptの閉鎖後](../../local/evidence/ui-fidelity/UIF-06-41/narrow-closed-pt.jpg) · [既存のView差](ui-fidelity-uif-05-85-2026-11-14.md)

D・L。同じプロセスでFileの最近使った項目からProjectを開き直した。両幅でSSBirdの13は2に戻り、CCは展開、第4小節のマーカーだけが見えた。13の追加曲線2本は隠れ、11の上昇は残った。初期状態、最初の確認中、破棄後、再読込後で両幅とも22ファイルのSHA-256・サイズ・更新時刻・inodeが一致した。900 ptの破棄後の採取はProjectを再度開いてSSBirdを開く前に行った。2プロセスは終了コード0。製品コードの変更はなく、Release CTestは145件成功した。[1280 ptの再読込](../../local/evidence/ui-fidelity/UIF-06-41/wide-reopened-var2-pt.jpg) · [900 ptの再読込](../../local/evidence/ui-fidelity/UIF-06-41/narrow-reopened-var2-pt.jpg) · [1280 ptの破棄後ファイル](../../local/evidence/ui-fidelity/UIF-06-41/wide-after-no-files.json) · [900 ptの再読込後ファイル](../../local/evidence/ui-fidelity/UIF-06-41/narrow-after-reopen-files.json) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-41/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-41/ctest-release.log)

## 受入と残項目

図36〜38のファイル別保存確認、Cancelからの復帰、Noでの破棄、Viewと保存済みの表示状態を受入。SEG-14 Pattern Controls本文と掲載38枚の照合を記録済みとした。原版収録実物・CC1の送出密度・11の再生選択条件など、先行ケースの残差は各記録に保持する。次は別資料のVariation 1・2同時表示と再生順の設定に進む。[資料台帳](../plans/macos-original-gui-source-register.md#uif-06-stylepattern和声12文書) · [次の原版資料](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#variation-ボタンと再生順の設定)
