# UIF-05-75 SfxCowのStartと論理開始

## 原版の観測

O。SEG-14の追試2枚を個別に目視した。SfxCowはStart `3:1:1:0`、End `3:4:1:-79`、配置63,882サンプル。名前の左端からドラッグすると1拍進み、Start `3:2:1:0`、End `4:1:1:-79` となる。本文の保存値は物理・論理開始がともに6,144→6,912 tick、長さ2,225 tick。照合済みの初回編集記録では、第2小節のSfxCowをWave PropertiesのBar上矢印で第3小節へ移した。[追試の開始画面](../../legacy/windows/docs/analysis/original-gui/figures/wavef-01-baseline.jpg) · [左端からの1拍移動](../../legacy/windows/docs/analysis/original-gui/figures/wavef-04-left-label-move.jpg) · [Bar上矢印の操作](../../legacy/windows/docs/analysis/original-gui/figures/wave-32-cow-start-move.jpg) · [原版の保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-followup.md#endlengthoffset-by)

## macOS Release版の変更と照合

L。変更前のReleaseで、第2小節の未割当項目にSfxCowを割り当て、Bar上矢印で移動した。Startは第3小節に進んだが、PerformanceのBelongs Toは第2小節に残り、保存した `waih` も物理6,144／論理3,072 tickだった。Wave PropertiesのStart変更にTimelineドラッグと同じ拍境界の計算を使い、Belongs Toの入力値が変わっていないときは移動前後の拍境界の差を論理開始に加える。Belongs Toも編集した場合は入力値を保存する。[変更前のBelongs To](../../local/evidence/ui-fidelity/UIF-05-75/before-performance.jpg) · [Properties](../../apps/desktop/src/editors/WaveEditor.cpp#L1719) · [Timeline](../../apps/desktop/src/editors/Timeline.cpp#L4179) · [論理時刻の計算](../../modules/formats/src/wave_track.cpp)

L。1280／900 ptで、Bar上矢印を1回押すとStartとBelongs Toは両方 `3:1:1:0`、Endは `3:4:1:-79` になった。1280 ptでUndoとRedoを行い、波形が第2・第3小節を往復した。両幅で波形名の左端から1拍ドラッグすると、StartとBelongs Toがともに `3:2:1:0`、Endは `4:1:1:-79` になった。配置63,882／音源63,868サンプルを維持し、900 ptで保存したドラッグ結果を別プロセスで再読込した。[1280 ptのStart](../../local/evidence/ui-fidelity/UIF-05-75/wide-properties.jpg) · [900 ptのBelongs To](../../local/evidence/ui-fidelity/UIF-05-75/narrow-performance.jpg) · [Undo](../../local/evidence/ui-fidelity/UIF-05-75/wide-undo.jpg) · [Redo](../../local/evidence/ui-fidelity/UIF-05-75/wide-redo.jpg) · [左端ドラッグ後](../../local/evidence/ui-fidelity/UIF-05-75/narrow-drag-wave.jpg) · [別プロセスのBelongs To](../../local/evidence/ui-fidelity/UIF-05-75/reopen-performance.jpg)

L。RIFFの独立検査で、両幅ともBar操作後は物理・論理開始6,144 tick、ドラッグ後は6,912 tick、長さは2,225 tickと確認した。変更前のSGPとBar操作後の差は論理開始だけで、Bar操作後とドラッグ後の差は2つの開始欄だけだった。別のコピーでは従来の6,144／3,072 tickを読み込み、Bar上矢印で9,216／6,144 tickとなることを確認した。続けてBelongs Toに第2小節を入力したままStartを第5小節へ移すと12,288／3,072 tickを保存した。各コピーのPROと依存20ファイルは入力とバイト一致。拍内の移動と既存の論理開始との差を `wave_selection` で検査し、Release CTestは145件成功した。[既存文書を移動した結果](../../local/evidence/ui-fidelity/UIF-05-75/offset-moved-performance.jpg) · [Belongs Toを同時に編集した結果](../../local/evidence/ui-fidelity/UIF-05-75/offset-explicit-performance.jpg) · [画面とRIFFの独立検査](../../local/evidence/ui-fidelity/UIF-05-75/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-75/ctest-release.log)

Bar操作と左端からの1拍移動を修正して受入。既存の論理開始は読み込んだ値を使用し、開始位置を編集すると拍境界の差だけ移す。原版との差として、Wave PropertiesのmacOSタイトルバーと下部の3ボタン、原版で左端ドラッグを記録した倍率との差を引き継ぐ。次は追試の右端と内側の入力判定、Undo後のPropertiesを照合する。
