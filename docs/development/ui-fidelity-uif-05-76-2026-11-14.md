# UIF-05-76 SfxCowの右端・内側とUndo後のProperties

## 原版の観測

O。SEG-14の追試4枚を個別に目視した。横ズームを1段上げたとき、小節間隔は120 px。第3小節の先頭は x=455 付近で、右端と内側の押下はそれぞれ x=542 と x=535。右端付近から左へ、内側から右へドラッグした後もStart `3:1:1:0`、End `3:4:1:-79`、Length 63,882サンプル。名前の左端は1拍移動でき、Undoで元の位置の青い波形に戻る。浮動Propertiesは位置と枠を保ち、タブの代わりに `No properties available` を表示する。[横ズーム](../../legacy/windows/docs/analysis/original-gui/figures/wavef-02-zoom.jpg) · [右端](../../legacy/windows/docs/analysis/original-gui/figures/wavef-03-right-edge.jpg) · [Undo](../../legacy/windows/docs/analysis/original-gui/figures/wavef-05-undo-move.jpg) · [内側](../../legacy/windows/docs/analysis/original-gui/figures/wavef-06-right-inner.jpg) · [押下と解放の座標](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-followup.md#波形のドラッグと選択)

## macOS Release版の変更と照合

L。UIF-05-75の2 Part入りのローカル入力を複製し、SfxCowの論理開始1欄を3,072から6,144 tickに合わせた。物理開始6,144 tick、長さ2,225 tick、レイヤーaのSfxCowとcのSfxSheep、空のPChannel 2を含む。横ズームを96から120 pt／小節へ1段上げ、1280／900 ptで照合した。両幅の画面上の第3小節は x=902〜903（2倍解像度）。右端 `(1076,426) → (1010,426)`、内側 `(1062,397) → (1180,397)`、左端 `(906,397) → (964,397)` を試した。[1280 ptの右端](../../local/evidence/ui-fidelity/UIF-05-76/wide-edge-main.jpg) · [900 ptの横ズーム](../../local/evidence/ui-fidelity/UIF-05-76/narrow-zoom.jpg) · [原版4枚のハッシュ](../../local/evidence/ui-fidelity/UIF-05-76/reference.sha256)

L。修正前は右端の押下で項目の選択が外れ、左端で移動した後のUndoはSegment Propertiesに切り替わった。Music Timeの展開済みレイヤーで、丸めた表示上の終端を選択の対象に含めた。移動には波形矩形内の押下を使い、重なる項目では矩形内のヒットを優先する。表示中のWave PropertiesはUndo／Redoで選択が解除されたときに同じ枠内の中央に案内を表示し、Waveを再選択すると項目の欄を表示する。[修正前の右端](../../local/evidence/ui-fidelity/UIF-05-76/before-edge-main.jpg) · [修正前のUndo](../../local/evidence/ui-fidelity/UIF-05-76/before-undo.jpg) · [波形のヒット判定](../../apps/desktop/src/editors/Timeline.cpp#L2231) · [浮動Properties](../../apps/desktop/src/Main.cpp#L630)

L。両幅で右端と内側のドラッグはSfxCowを赤く選択し、開始・終了・63,882サンプルを保持した。内側は未選択と選択済みで試した。左端ドラッグはStart `3:2:1:0`、End `4:1:1:-79` へ1拍移動。Undoで青い波形が元の位置に戻り、同じ浮動窓にタブのない案内が出た。900 ptではRedoで1拍進んだ青い波形と案内を確認し、再度Undoした。[1280 ptのUndo](../../local/evidence/ui-fidelity/UIF-05-76/wide-undo.jpg) · [900 ptの1拍移動](../../local/evidence/ui-fidelity/UIF-05-76/narrow-moved.jpg) · [900 ptのRedo](../../local/evidence/ui-fidelity/UIF-05-76/narrow-redo.jpg) · [900 ptの内側](../../local/evidence/ui-fidelity/UIF-05-76/narrow-inner.jpg)

L。RIFFを独立に検査した。右端ドラッグ後のSGPは両幅とも入力と全バイト一致。左端で移動して保存した差は物理・論理開始の各6,912 tickのみ。Undoと内側のドラッグ後は各Projectの22ファイルが入力と全バイト一致した。Release CTestは145件成功。[画面とRIFFの独立検査](../../local/evidence/ui-fidelity/UIF-05-76/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-76/ctest-release.log)

修正して受入。表示端の判定は原版の観測座標をもとにした近似で、Windowsの判定幅境界と押下中のカーソルは未確認。macOSのネイティブタイトルバーとWave Propertiesの高さの差は継続。次は無名レイヤーへのドロップとレイヤー・Partの区切りを照合する。
