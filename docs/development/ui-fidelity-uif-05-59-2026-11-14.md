# UIF-05-59 Waveの照合後のProject閉鎖とSnap To Zeroの初期化

## 原版の観測

O。DirectMusic Producer 5.3.0.900でWaveの編集状態を戻してProjectを閉じると、開始時と同じProducerウィンドウが1件残った。最終画像では子窓のない灰色の作業領域、空の白いTreeと空欄のStatus Barを表示している。Viewでチェックが付いているのはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目。ここでSEG-14のWaveエディターのループ方式・終点検索の掲載43枚を目視し終えた。[終了時のView](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-79-final-view.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#保存で復元される値とエディターの状態)

O。別の再起動調査では、原版SfxCowをSnapオフのまま通常終了し、別プロセスで開き直すと赤い選択は消え、Snapがオンに戻った。同じドラッグで、サンプル端点は22,016〜33,024から22,008〜33,010へ移った。原版画像はUIF-04-88で照合済み。今回のMacでは入手済みのSfxCowのPCMで再検証した。[原版の再起動観測](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-restart.md#snap-to-zero-をオフにして再起動) · [先行照合](ui-fidelity-uif-04-88-2026-11-14.md)

## macOS Release版の照合

L。UIF-05-58の修正版と同じ実行コードを使い、設定を分離したBundleで1280／900 ptを試した。Cowで終点を検索し、AlarmとRoosterを開いた後にUndoとSnapの切替でCowを元に戻した。900 ptではPropertiesでLoop and Release、25,541〜42,921とLength 17,381を確認し、F11でシートを閉じてからFileのClose Projectを選んだ。両幅とも保存確認なしで閉じた。閉鎖前後のPIDと起動時刻は一致し、文書子窓が消え、TreeとWindowの文書一覧は空になった。Primaryは空欄でx100%を表示し、空のStatus Barが残った。Viewには原版と同じ4項目だけがチェックされた。[1280 ptのView](../../local/evidence/ui-fidelity/UIF-05-59/main-view.jpg) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-05-59/narrow-view.jpg) · [900 ptの作業領域](../../local/evidence/ui-fidelity/UIF-05-59/narrow-closed.jpg)

L。再起動試験ではProjectを開いた状態でCowのSnapをオフにし、Zoom 1:64で選択を作って通常終了した。次のプロセスにはProjectの引数を渡さず、同じ設定から復元されたTreeを展開してCowを開いた。両幅で赤い選択はなく、Snapがオンに戻った。同じ座標をドラッグした結果はオフ時22,016〜33,024、オン時22,008〜33,010で、両幅とも原版と一致した。Macの再起動直後の本体は1280 ptで開いたため、900 ptの再測定では終了前と再起動後の両方で手動で幅を揃えた。[1280 ptの再起動後のメニュー](../../local/evidence/ui-fidelity/UIF-05-59/main-restarted-on-menu.jpg) · [900 ptの終了前](../../local/evidence/ui-fidelity/UIF-05-59/narrow-off-drag.jpg) · [900 ptの再起動後](../../local/evidence/ui-fidelity/UIF-05-59/narrow-on-drag.jpg)

既存実装で受入。閉鎖画面ではUIF-05-40で記録した作業領域の明度差とMacの追加操作が見える。原版画像のPropertiesは有効表示に見え、Macでは文書がないと灰色になる。原版で閉鎖直後にPropertiesを実行した結果は未観測。両幅ともPRO・3 WVP・2 SGPは入力と全バイト一致し、すべて通常終了した。Release CTest 145件成功。[UIF-05-40の画面比較](ui-fidelity-uif-05-40-2026-11-14.md) · [寸法・プロセス・保存物の検証](../../local/evidence/ui-fidelity/UIF-05-59/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-59/ctest-release.log)
