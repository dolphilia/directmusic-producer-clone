# UIF-05-77 無名レイヤーへのドロップとWave Partの境界

## 原版の観測

O。SEG-14の追試3枚を個別に目視した。SfxCowの名前の左端 `(457,199)` から下の無名行 `(603,247)` に落としても、赤い波形はレイヤーaの同じ時刻に残る。レイヤーaの下端の左枠 `(262,231)` から `(262,251)` へドラッグすると、行高を保ち、波形の選択を解除してWave Track PropertiesのWave PartタブにPChannel 1（Oboe）を表示する。Part間の左枠 `(222,272)` から `(222,330)` へのドラッグでは、境界の位置を保ち、下のPChannel 2（Strings）を選ぶ。[無名行へのドロップ](../../legacy/windows/docs/analysis/original-gui/figures/wavef-07-unnamed-layer-drop.jpg) · [レイヤー間](../../legacy/windows/docs/analysis/original-gui/figures/wavef-08-layer-divider.jpg) · [Part間](../../legacy/windows/docs/analysis/original-gui/figures/wavef-09-part-divider.jpg) · [原版の操作と座標](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-followup.md#波形のドラッグと選択)

## macOS Release版の変更

L。UIF-05-76と同じローカル入力を複製した。120 pt／小節で、SfxCowはレイヤーa、SfxSheepはc、PChannel 2は空。変更前のReleaseでは無名行へのドロップでSfxCowがb、Start `4:1:4:0` に移った。別のPartへ向けて境界をドラッグするとPChannel 1が選ばれたままだった。[変更前の配置](../../local/evidence/ui-fidelity/UIF-05-77/before-drop.jpg) · [変更前のPart境界操作](../../local/evidence/ui-fidelity/UIF-05-77/before-part.jpg)

L。展開したMusic Timeの単一Waveを移すときは、同じPart内で波形のある行を移動先とし、無名行に離した場合は移動のプレビューを破棄する。解放座標で行を再判定する。レイヤー見出しの上下端からはPartを選択し、見出し内のクリックではレイヤー内の項目を選択する。Part間の左枠で始めたドラッグは、左枠で解放した側のPartを選択する。どちらの境界操作もレイヤーやPartの高さを編集しない。[レイヤー見出し](../../apps/desktop/src/editors/Timeline.cpp#L287) · [ドロップの判定](../../apps/desktop/src/editors/Timeline.cpp#L4050) · [Part選択の確定](../../apps/desktop/src/editors/Timeline.cpp#L4198)

## 照合結果

L。1280／900 ptで、無名行へ落としたSfxCowは赤い状態でaに残り、Start `3:1:1:0`、End `3:4:1:-79`、Length 63,882サンプルを保持した。レイヤー間の左枠をドラッグすると波形は青くなり、Wave PartタブはPChannel 1を表示した。Part間の左枠では下側の黄色い選択表示とPChannel 2を確認した。900 ptでは浮動Propertiesを開いたまま3操作を通し、同じ窓でPChannel 2に切り替わった。画面の独立検査では、操作前後でレイヤーとPartの境界線の座標が一致した。[1280 ptのドロップ](../../local/evidence/ui-fidelity/UIF-05-77/wide-drop-main.jpg) · [1280 ptのPChannel 1](../../local/evidence/ui-fidelity/UIF-05-77/wide-layer.jpg) · [900 ptのPChannel 2](../../local/evidence/ui-fidelity/UIF-05-77/narrow-part.jpg) · [開いたままのProperties](../../local/evidence/ui-fidelity/UIF-05-77/narrow-open-part.jpg)

L。両幅で保存したSGPは、SfxCowの物理・論理開始6,144 tick、長さ2,225 tick、レイヤーaを保持した。依存文書を含む各22ファイルが入力と全バイト一致した。回帰用にはbにSfxSheepがあるUIF-05-70の入力を複製し、SfxCowをaからbへ縦移動した。Undo／Redoでレイヤーが往復し、保存差はSfxCowのレイヤー番号1欄のみ。Release CTestは145件成功。[既存レイヤーへの移動](../../local/evidence/ui-fidelity/UIF-05-77/populated-move.jpg) · [画面とRIFFの独立検査](../../local/evidence/ui-fidelity/UIF-05-77/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-77/ctest-release.log)

修正して受入。原版の記録から無名行での結果を採用し、波形のある行への移動は既存のMac操作として維持した。原版でその移動が成立する条件と、ドラッグ中のカーソルは未確認。Wave PartタブのPlay表示は、このローカル入力では「in order from first」で、原版の「in random order」と異なる。次はProject Treeのファイル行・Wave子ノードからのドロップを照合する。
