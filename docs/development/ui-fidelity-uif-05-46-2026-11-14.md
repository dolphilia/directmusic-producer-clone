# UIF-05-46 Waveの終点検索とUndo

## 原版の観測

O。Forward 25,541〜36,543で上段のLoop Lockをオンにし、Snap To Zeroで38,217〜42,922を選ぶ。右クリックの **Find Best Loop End From Selection** は有効で、実行すると始点と選択を保ち、End 42,921、灰色のLength 17,381になった。Editの **Undo Find Best Loop End** はEndを36,543へ戻し、赤い範囲を保ったまま波形を横へ送った。Zoomは1:64のまま。Lockを外し、赤い範囲の外から右クリックして再実行すると、同じ42,921になった。[Lock中のメニュー](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-29-best-menu-locked.jpg) · [検索直後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-30-best-end-under-loop-lock.jpg) · [EditのUndo](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-31-edit-menu-best-end.jpg) · [Undo後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-32-undo-best-end.jpg) · [Lockオフの再実行](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-33-best-end-unlocked-same-range.jpg)

D。配布版 `DLSDesigner.ocx` 5.3.0.900のメニューIDと呼出先を静的に確認した。ループ始点の周囲128サンプルと各候補の周囲128サンプルを照合し、絶対差の合計が最小の候補を採る。同値は後の候補を使い、最後の候補を含める。配布版SfxCowのPCMでも、選択範囲内の最小値612,275を境界42,922で得た。PropertiesのEndはこの境界の1サンプル手前。Undo経路は水平範囲を再計算し、表示範囲から外れた選択中央の代わりに表示中央を使う分岐と、終端後100論理単位を見込む計算を持つ。原版画像の赤帯はUndoで約87 px左に移った。[検索とスクロールの命令抜粋](../../local/evidence/ui-fidelity/UIF-05-46/search-original.txt) · [PCMの独立計算](../../local/evidence/ui-fidelity/UIF-05-46/verify.py)

## macOS Release版の変更と照合

L。修正前は隣接2サンプルだけで評価し、同じ候補帯の終点が38,412になった。通常の波形面のmono PCM検索を128サンプルの比較へ変更し、追加のWave Toolsとステレオは従来の接続誤差探索を使う。検索をUndoしたときは選択を中央へ寄せ、終端の余白を含む水平スクロール範囲で制限する。原版の写真を基に赤い選択を合わせ、1280／900 ptとも波形左端からの相対位置を使った。端に丸めた操作座標で選択始点が異なったため、Macの開始座標を1 pt左へ調整して38,217〜42,922を得た。[修正前の数値](../../local/evidence/ui-fidelity/UIF-05-46/before-locked-props.jpg) · [検索の実装](../../modules/formats/src/wave_edit.cpp) · [Waveのスクロール](../../apps/desktop/src/editors/WaveEditor.cpp)

L。両幅で右クリックから検索し、始点25,541・End 42,921・Length 17,381、Selection Length 4,706を確認した。EditからUndoすると元の36,543とLength 11,003に戻った。右スクロール量は1280 ptで2,496サンプル、900 ptで17,721サンプル。選択範囲とステータスバーの00.868〜00.975を保持した。1280 ptの波形は39 pt左に移り、原版の約87 pxとは差が残った。Lock解除後は赤帯外の右クリックから同じ結果を得た。右クリックメニューのFade／Resampleなどには未照合の差があり、浮動PropertiesはF11で開き直して確認した。[1280 ptのLock中](../../local/evidence/ui-fidelity/UIF-05-46/main-locked-props.jpg) · [Undoのメニュー](../../local/evidence/ui-fidelity/UIF-05-46/main-edit.jpg) · [1280 ptのUndo](../../local/evidence/ui-fidelity/UIF-05-46/main-undo-wave.jpg) · [900 ptの再実行](../../local/evidence/ui-fidelity/UIF-05-46/narrow-unlocked-props.jpg)

修正して受入。試験用の未保存変更を破棄し、WVP・PRO・両SGPは入力のSHA-256と全件一致した。保存済みWVPにはForward、Start 25,541、Length 11,003が残った。ReleaseビルドとCTest 145件が成功した。ステレオの原版アルゴリズムと再生音は未照合。始点より前と0〜0の操作は後続で照合する。[検証結果](../../local/evidence/ui-fidelity/UIF-05-46/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-46/ctest-release.log)
