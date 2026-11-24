# UIF-06-85 SignpostのCadenceとドラッグ後の位置

## 原版と比較入力

O。図34では第2小節先頭の `^F` が白字で、選択小節は紺から黒への濃淡で塗られ、明るい拍線が通る。同じ行の隣の小節は淡い黄色。位置線は第2拍付近にあり、選択小節内では青緑に見える。図35は本文にあるラベル付近から第3小節左寄りへのドラッグの解放直後。第2小節のラベル・選択を保持し、位置線はドラッグの開始点付近へ移った。ドラッグに関する資料は解放直後の図と本文の説明に限られる。本文と図34・35のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-chordmap-signpost.md#signpost-の挿入cadence-トラック設定) · [図34](../../legacy/windows/docs/analysis/original-gui/figures/harm-34-signpost-caret-label.jpg) · [図35](../../legacy/windows/docs/analysis/original-gui/figures/harm-35-signpost-dragged.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-85/reference.sha256)

L。UIF-06-84のProject2を幅ごとに複製した。Segment1の第2小節先頭にGroup F・Cadenceオフがあり、Chordmap1の割当と既存のChordを含む。図34・35ではChordmap行が `Empty` で、Macでは比較入力の参照を保存照合に使った。変更前の通常幅はCadenceオンで `^F` と単色の黒い選択を表示した。ドラッグするとラベルと選択が第3小節へ移り、位置が `3:1:0` になった。Cadenceオンと移動をUndoして通常終了し、比較コピーの4ファイルは入力と全バイト・更新時刻が一致した。[比較入力](ui-fidelity-uif-06-84-2026-11-16.md#保存値と判定) · [変更前のドラッグ後](../../local/evidence/ui-fidelity/UIF-06-85/baseline-dragged-detail.png)

## 選択の描画とドラッグ

L。macOS 15.6.1のRelease、1280／900 pt、Retina 2×、子窓最大化で照合した。第2小節第2拍付近を選んでF11を押し、`Precede Signpost with Cadence` をオンにした。閉じると第2小節先頭に白字の `^F`、選択小節に紺から黒への濃淡と拍線、隣のセルに淡い黄色が出た。位置線は `2:2:31`／`2:2:60` に残る。選択小節内の重なる区間だけ青緑で描画し、外側は赤を使った。色と短いラベルの縦位置は図から決めたMac側の近似。[通常幅の選択](../../local/evidence/ui-fidelity/UIF-06-85/wide-selected-detail.png) · [狭幅の選択](../../local/evidence/ui-fidelity/UIF-06-85/narrow-selected-detail.png) · [選択と拍線の実装](../../apps/desktop/src/editors/Timeline.cpp#L4939)

L。ラベル付近から第3小節左寄りにドラッグした。押下で選択と位置線を設定し、Signpostには移動プレビューや解放時の移動を起動しない処理にした。実機の採取は押下前と解放直後。両幅の解放後も第2小節を選択したままで、位置線は開始点の `2:1:133`／`2:1:188` に留まった。再選択せずにF11を押すとF・Cadenceオンが開いた。通常幅で隣のChords行のドラッグとUndoを再確認した。[通常幅の解放直後](../../local/evidence/ui-fidelity/UIF-06-85/wide-dragged-detail.png) · [狭幅の解放直後](../../local/evidence/ui-fidelity/UIF-06-85/narrow-dragged-detail.png) · [F11で再確認](../../local/evidence/ui-fidelity/UIF-06-85/narrow-dragged-properties.txt) · [押下処理](../../apps/desktop/src/editors/Timeline.cpp#L5685) · [Chordsの回帰確認](../../local/evidence/ui-fidelity/UIF-06-85/wide-chord-undone.txt)

## 保存値と判定

L。両幅でCadenceオンの時点でSegment1とProject2を保存し、ドラッグの前に4ファイルを複製した。ドラッグ後の文書に未保存マークは出ず、通常終了と別起動の後まで4ファイルの全バイトと更新時刻が一致した。別起動は `--open` の指定を省き、第2小節先頭の `^F` とF11のF・Cadenceオンを確認した。独立したRIFF読取で `sgnp` の3072 clocks、0起点の小節1、`0x00008020` を確認。2526バイトのSGPで変更はCadenceビットのみで、Chordmap参照を含む他8トラックも一致した。CDPとSegment2は入力と全バイト・更新時刻が一致し、PROの変更はSegment1の更新時刻欄に限られた。Release CTest 145件成功。[別起動の行](../../local/evidence/ui-fidelity/UIF-06-85/narrow-reopened-detail.png) · [別起動のProperties](../../local/evidence/ui-fidelity/UIF-06-85/narrow-reopened-properties.jpg) · [検証結果](../../local/evidence/ui-fidelity/UIF-06-85/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-85/ctest-release.log)

図34・35を目視し、資料は累計22／31。Cadenceの表示、ドラッグを解放したときの配置・選択と位置線、保存と別起動を受入。ドラッグを保持している間の画面、原版の他のドラッグ手順、文字と色の細部、原版生SGPとの直接比較は保留。[資料台帳](../plans/macos-original-gui-source-register.md)
