# UIF-06-40 別プロセスでのCC展開とVariationの復元

## 原版の図と入力

O。図28・29を個別に目視した。原版では13のVariation 2を保存し、Wave/MIDI Export Toolbarを隠してFile > Exit。Producerのプロセスが終了してから同じEXEを起動した。SSBirdを開き直すと、CCは展開され、13のVar Switch Pointは第4小節だけ、Mono ATとMod Wheelは後半に見える。1に戻すと13の第3小節の上昇、第4小節の下降、第5小節のマーカーが現れ、11には上昇があり下降はない。図28のOffsetは `00:00:00.000`、図29では `00:00:00.153`。本文と両図を調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` に照合した。原版の再起動ログと保存SGPは参照先と調査2コミットで未取得。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-controls.md#別プロセスでの復元と-part-タブ下部) · [図28](../../legacy/windows/docs/analysis/original-gui/figures/patcc-28-reopened-variation2.jpg) · [図29](../../legacy/windows/docs/analysis/original-gui/figures/patcc-29-reopened-variation1.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-40/reference.sha256)

D。UIF-06-39で2件の試験音をC7・キー84に補正したFarmGameProjectのVariation 1版を両幅用に複製した。各コピーは22ファイル。試験用の設定は前回のTimelineの拡大率とスクロール位置を引き継ぎ、収録ツールバーが表示された状態から始めた。VariationマスクとCC展開はSGPから読み込み、アプリで切り替えた。[入力の来歴](ui-fidelity-uif-06-39-2026-11-15.md#原版の図と入力) · [1280 ptの初期ファイル](../../local/evidence/ui-fidelity/UIF-06-40/wide-initial.json) · [900 ptの初期ファイル](../../local/evidence/ui-fidelity/UIF-06-40/narrow-initial.json)

## macOS Release版での照合

L。1280／900 ptでSSBirdを開き、13の2をダブルクリックして単独表示にした。1280 ptでは13のCCをいったん折りたたみ、`AT(M), ModWh` の要約から展開し直した。両幅で2とCCの展開を保存し、ViewでWave/MIDI Export Toolbarを隠してFile > Quit。1280 ptの終了時は残っていたProjectの保存確認でSaveを選んだ。両プロセスの終了コードは0で、設定に `export=0` と前回のProjectパスが残った。[折りたたみ](../../local/evidence/ui-fidelity/UIF-06-40/wide-cc-collapsed.jpg) · [1280 ptの終了前](../../local/evidence/ui-fidelity/UIF-06-40/wide-before-exit-pt.jpg) · [900 ptの終了前](../../local/evidence/ui-fidelity/UIF-06-40/narrow-before-exit-pt.jpg) · [終了時の保存確認](../../local/evidence/ui-fidelity/UIF-06-40/wide-quit-save-prompt.txt)

L。終了したPIDと異なる別プロセスを、同じ試験用設定で起動した。前回のFarmGameProjectが自動で読み込まれ、最初はTreeのルートが閉じていた。手動でルートを展開し、SSBirdを開いた。比較用に子窓を最大化する前から13の2、CCの展開、収録ツールバーの非表示、縦スクロール位置475を確認した。900 ptではアプリの起動直後に幅を合わせ直した。最大化後の両幅で13のMono ATと後半のMod Wheel、第4小節だけのマーカー、11の上昇を確認した。[起動直後のTree](../../local/evidence/ui-fidelity/UIF-06-40/wide-reopened-project.txt) · [子窓を最大化する前](../../local/evidence/ui-fidelity/UIF-06-40/wide-reopened-as-is-pt.jpg) · [1280 ptの復元](../../local/evidence/ui-fidelity/UIF-06-40/wide-reopened-var2-pt.jpg) · [900 ptの復元](../../local/evidence/ui-fidelity/UIF-06-40/narrow-reopened-var2-pt.jpg)

L。13の1をダブルクリックすると、第3小節の上昇、第4小節の下降、第5小節のマーカーが再表示された。11の上昇は両状態で同じ位置にあり、第4小節に下降はなかった。13のCCは展開したままで、カーソルは `1:1:0`・Offset `00:00:00.000` に留まった。図29ではOffsetが153 ms進んでおり、ピアノロール上の既存音符と鍵盤の位置にも差が見える。今回の受入は保存状態の復元とVariationの表示切替の範囲とした。[1280 ptの1](../../local/evidence/ui-fidelity/UIF-06-40/wide-switched-var1-pt.jpg) · [900 ptの1](../../local/evidence/ui-fidelity/UIF-06-40/narrow-switched-var1-pt.jpg) · [曲線とマーカーの画像照合](../../local/evidence/ui-fidelity/UIF-06-40/verification.json)

D・L。両幅の2のSGP、1へ切り替えて保存したSGPは、それぞれUIF-06-39の補正済みコピーと全バイト一致した。1／2の保存差は13の `pprc` マスクの1バイトで、11・13の展開対象の `cvau` は0。PROで更新されたのはSSBirdの `filh` にあるファイル時刻とサイズだけだった。サイズは引き継いだ参照の12,856から実ファイルの21,344バイトに更新された。参照名、GUID、残り20文書のSHA-256は保持された。4プロセスとも終了コード0。製品コードの変更はなく、Release CTestは145件成功した。[両幅の保存照合](../../local/evidence/ui-fidelity/UIF-06-40/verification.json) · [照合コード](../../local/evidence/ui-fidelity/UIF-06-40/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-40/ctest-release.log)

## 受入と残項目

図28・29の別プロセスでのVariation 2とCC展開の復元、収録ツールバーの非表示、1への表示切替と対象外文書の保持を受入。既存音符の位置とOffsetの差を記録した。次は図36〜38に沿い、1への変更を保存せずProjectを閉じ、保存済みの2が保持されることを確認する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース)
