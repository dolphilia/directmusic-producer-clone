# UIF-05-79 Wave Partの全選択と複数項目のProperties

## 原版の観測

O。SEG-14の追試3枚を個別に目視した。SfxCowを選んでCtrl+Aを押すと、Waveタブの参照名と時刻が空欄になった。Loopタブは灰色のチェックが入り、Start・End・Lengthの時刻とSamplesが空欄になった。Partの下矢印を押すと空のレイヤーbの下にSfxSheepが赤で表示され、Wave PropertiesはWaveタブを表示していた。PChannel 2は空だった。[Loopタブ](../../legacy/windows/docs/analysis/original-gui/figures/wavef-17-multi-loop.jpg) · [Waveタブ](../../legacy/windows/docs/analysis/original-gui/figures/wavef-18-multi-wave.jpg) · [レイヤーcの選択](../../legacy/windows/docs/analysis/original-gui/figures/wavef-19-layer-c-selected.jpg) · [追試本文](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-followup.md#波形のドラッグと選択)

## macOS Release版の変更と照合

L。UIF-05-77のローカル入力を複製し、120 pt／小節、PChannel 1のaにSfxCow、cにSfxSheep、PChannel 2に空のPartを用意した。修正前から全選択は同じPartで表示Variationに合う画面外のSfxSheepに届いていた。複数選択後のF11で、Wave項目のシートからSegment全体のPropertiesへ切り替わっていた。[修正前のProperties](../../local/evidence/ui-fidelity/UIF-05-79/before-properties.jpg) · [修正前の画面外選択](../../local/evidence/ui-fidelity/UIF-05-79/before-offscreen.jpg) · [全選択の範囲](../../apps/desktop/src/editors/Timeline.cpp#L2435)

L。単独選択と複数選択で同じ浮動ウィンドウと4タブを使い、選択を切り替えたときは開いていたタブを引き継ぐようにした。複数選択では参照名、時刻とサンプル値を空欄にし、Loopに灰色のチェックを表示する。End・Lengthなどの無効な鍵は記号を描かず、項目単位の適用・復帰・参照元ボタンは隠した。複数選択時は入力と適用を無効にした。[Propertiesの切替](../../apps/desktop/src/Main.cpp#L4121) · [複数選択時の表示](../../apps/desktop/src/editors/WaveEditor.cpp#L1332)

L。1280／900 ptでSfxCowを選んで全選択し、Wave・Loopタブの空欄と編集の無効状態を確認した。下矢印で1行スクロールすると、SfxSheepが赤で現れ、Wave Propertiesは複数選択の表示を保持した。PChannel 2に項目はなく、1280 ptでヘッダーから同PartのPropertiesを開いてPChannel 2を確認した。SfxSheepだけを選び直すとWaveタブに参照名 `FarmGameProject: SfxSheep` とStart `4:4:2:0` が戻った。[1280 ptでのWaveとレイヤーc](../../local/evidence/ui-fidelity/UIF-05-79/wide-c-properties-final.jpg) · [1280 ptでのLoop](../../local/evidence/ui-fidelity/UIF-05-79/wide-multi-loop.jpg) · [900 ptでのレイヤーc](../../local/evidence/ui-fidelity/UIF-05-79/narrow-c-main-final.jpg) · [900 ptでのWave](../../local/evidence/ui-fidelity/UIF-05-79/narrow-c-properties-final.jpg) · [900 ptでのLoop](../../local/evidence/ui-fidelity/UIF-05-79/narrow-multi-loop-final.jpg) · [SfxSheepの単独選択](../../local/evidence/ui-fidelity/UIF-05-79/wide-single-sheep.jpg)

L。両幅で通常保存し、Segment1.sgpを含む21文書が入力と全バイト一致した。Projectの差はSegment1.sgpの `filh` にある更新時刻だけで、実ファイルの更新時刻と一致した。保存した `waih` の物理開始・論理開始・長さは、SfxCowが6,144／6,144／2,225 tick、SfxSheepが11,712／11,520／1,787 tick。レイヤーaとc、参照GUIDも維持した。Release CTestは145件成功。[アクセシビリティの記録](../../local/evidence/ui-fidelity/UIF-05-79/accessibility.json) · [保存ファイルと画面の独立検査](../../local/evidence/ui-fidelity/UIF-05-79/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-79/ctest-release.log)

複数選択の表示を修正して受入。I。Macでは複数選択を読み取り専用とした。原版で参照名のリストを操作できるか、PerformanceとVariationsを複数項目に適用できるかは未観測。原版は浮動窓が低く、Wave・Loopの固定ラベルは暗色、Loopの無効なSamples欄は灰色。Macでは既存の浮動窓の寸法を使い、固定ラベルも灰色、Samples欄は白地のまま無効になる。次はEndとLengthの鍵を切り替えたときのStart・長さ・波形を照合する。
