# UIF-06-51 自然終了後の収録欄・標準ViewとProjectの閉鎖

## 原版と入力

O。SEG-14の図27〜29を個別に目視した。図27は17小節の自然終了後で、Variationの赤い番号とMIDIのファイル名が消え、Offsetは0.000秒。図28では空の作業領域でProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目にチェック。図29では同じ本体に空のTree、灰色の作業領域、空の再生先が残る。本文では書き出しツールバーを隠してからFile > Close Project FarmGameProjectを選んだ。本文と3図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のSHA-256と一致。原版の開始・終了時のウィンドウ記録JSONは手元と調査2コミットで未取得。[図27](../../legacy/windows/docs/analysis/original-gui/figures/varplay-27-after-natural-stop.jpg) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/varplay-28-compact-view.jpg) · [図29](../../legacy/windows/docs/analysis/original-gui/figures/varplay-29-closed-project.jpg) · [原版の手順](../../legacy/windows/docs/analysis/original-gui/seg-14-variation-playback.md#終了時の状態) · [資料のハッシュ](../../local/evidence/ui-fidelity/UIF-06-51/reference.sha256)

D。UIF-06-50のExit削除版を幅ごとに複製した。SSBirdは17小節、1/4、100 BPM。第1・4小節に1CM7と2C♯M。PChannel 13は両Variation表示で、第4小節にVariation 1のEnterが残る。[削除版の来歴](ui-fidelity-uif-06-50-2026-11-15.md#対照版の編集と再読込)

## 修正と自然終了の照合

L・D。修正前の1280 ptでは、自然終了で出力名が消え、書き出しツールバーを隠した後も標準4項目がオンだった。Projectを閉じるとステータス欄に `Captured wide.mid` が残った。Projectの切替時に完了済みの音声書き出し・WAV収録・MIDI収録の結果を消すようにした。今回GUIで前後を照合したのはMIDIの完了通知。[修正前の閉鎖画面](../../local/evidence/ui-fidelity/UIF-06-51/wide-closed.jpg) · [修正前のモニター](../../local/evidence/ui-fidelity/UIF-06-51/wide-closed-monitor.json) · [結果の消去処理](../../apps/desktop/src/Main.cpp#L3211)

L・D。修正版の1280／900 ptで両表示のままMIDIを待機させ、Play From Startで第17小節まで収録した。再生中はVariation 2が赤く、900 ptは第17小節へ横追従した。自然終了は10.200秒・13,056 tick。赤い番号と出力欄の名前が消え、赤い縦線は再生位置から先頭の編集カーソルに戻った。位置欄はOffset 0.000秒、Arm MIDI Captureは無効、Discard MIDI Takeは消えた。修正前と修正版の合計3本はUIF-06-50の削除版SMFと全バイト一致。チャンネル13は13音で、最後は12,672 tickのキー97。48 kHzのCore Audio callbackでDLS発音フレーム、収録ドロップ0を確認した。[900 ptの第17小節](../../local/evidence/ui-fidelity/UIF-06-51/narrow-fixed-bar17.jpg) · [自然終了後](../../local/evidence/ui-fidelity/UIF-06-51/narrow-fixed-ended.jpg) · [収録SMF](../../local/evidence/ui-fidelity/UIF-06-51/narrow-fixed.mid)

## 標準View・閉鎖・復元

L。両幅でViewのWave/MIDI Export Toolbarをオフにし、Projectを閉じる前後のチェックが標準4項目であることを確認した。File > Close Project FarmGameProjectを選ぶと、同じプロセスの本体1窓に戻り、子窓、Tree項目、再生先、ステータス欄の通知が消えた。Play From StartとRecord MIDIは無効で、モニターは再生・収録停止、ボイス0。原版では閉鎖後にもヘルプ案内とテンポ100.00が表示され、Macでは両欄が空になる。無文書時のTransportアイコンの色にも差がある。[閉鎖後のView](../../local/evidence/ui-fidelity/UIF-06-51/wide-fixed-closed-view.jpg) · [1280 ptの閉鎖画面](../../local/evidence/ui-fidelity/UIF-06-51/wide-fixed-closed.jpg) · [900 ptの閉鎖画面](../../local/evidence/ui-fidelity/UIF-06-51/narrow-fixed-closed.jpg)

L・D。同じウィンドウのFile履歴から保存済みProjectを開き直した。書き出しツールバーは非表示のまま、両コードと13の両表示が戻り、第4小節のF11はEnterとVariation 1だけがオン。再度閉じた時点でも通知は空だった。各幅22ファイルは入力と全バイト一致。Release CTestは145件成功。[再読込したコード](../../local/evidence/ui-fidelity/UIF-06-51/wide-fixed-reopened-chords.jpg) · [900 ptの再読込したマーカー](../../local/evidence/ui-fidelity/UIF-06-51/narrow-fixed-reopened-marker-properties.jpg) · [独立照合](../../local/evidence/ui-fidelity/UIF-06-51/verification.json) · [照合スクリプト](../../local/evidence/ui-fidelity/UIF-06-51/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-51/ctest-release.log)

## 判定

自然終了の表示、標準4項目、同じ本体での閉鎖・復元を修正して受け入れた。再生順資料は累計29／29図。UIF-06-48・50のCC1密度と赤い番号の切替時刻は保留を継続する。次は単独試聴資料の図01〜05を用い、比較用7小節で2音の表示と選択の追従を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
