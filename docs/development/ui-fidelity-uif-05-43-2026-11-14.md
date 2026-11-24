# UIF-05-43 WaveのSelection Lockとドラッグ後のカーソル

## 原版の観測

O。ループのないSfxCowをZoom 1:64で開き、Snap To Zeroをオフにして22,016〜33,024を選ぶ。下段のLockをオンにするとLengthは11,009のまま灰色になった。Selection Startの上スピンを1回押すとStart 22,017、End 33,025になり、Lengthは保たれた。[Lockオン](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-11-selection-lock-on.jpg) · [Startを上スピンで移動](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-12-selection-lock-start-step.jpg)

O。Lockをオンにしたまま別の場所を `(741, 360) → (790, 360)` にドラッグすると、赤い帯が消え、解放位置に1本の赤線が残った。PropertiesはStartとEndが38,848、Lengthが1、Lockはオン。Status Barには両端が38,848、時刻がともに00.882と表示された。押下中の途中経過は未観測。[ドラッグ解放後](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-13-selection-lock-drag.jpg) · [原版の手順](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#snap-to-zero-と範囲選択)

## macOS Release版の変更と照合

L。修正前もStartとEndは1サンプルずつ移動し、ロック中のドラッグは解放位置に収まった。Status Barは解放後にファイル形式を表示していた。解放位置のサンプルと時刻を表示し、通常の範囲選択と同じ欄幅を使うようにした。範囲を要求する編集コマンドの判定は既存のまま。通常のクリックでは再びファイル形式を表示する。[WaveEditor](../../apps/desktop/src/editors/WaveEditor.cpp) · [Status Barの配置](../../apps/desktop/src/Main.cpp)

L。配布版SfxCow由来のループなしWVPを開き、1280／900 pt、Retina 2倍、子窓最大化で照合した。波形左端からの相対位置を揃え、画面上の1,486→1,584 pxをドラッグした。両幅でグレーのLength 11,009、上スピンで22,017〜33,025への移動、離した位置の赤線と両端の時刻00.882、F11で開き直したPropertiesの38,848／38,848／1とLockオンを確認した。900 ptでLockを解除して通常クリックすると、ファイル形式が再表示された。浮動Propertiesの外枠はmacOS標準の表示を使う。[1280 ptの上スピン後](../../local/evidence/ui-fidelity/UIF-05-43/main-step.jpg) · [1280 ptのカーソル](../../local/evidence/ui-fidelity/UIF-05-43/main-drag.jpg) · [900 ptのカーソル](../../local/evidence/ui-fidelity/UIF-05-43/narrow-drag.jpg) · [Propertiesのカーソル値](../../local/evidence/ui-fidelity/UIF-05-43/main-cursor.jpg)

修正して受入。WVP、PRO、両SGPは試行前後で全バイト一致し、WVPのPCMとループ0件を確認した。ReleaseビルドとCTest 145件が成功した。音声試験は実施していない。[検証結果](../../local/evidence/ui-fidelity/UIF-05-43/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-43/ctest-release.log)
