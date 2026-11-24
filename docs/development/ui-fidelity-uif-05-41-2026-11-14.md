# UIF-05-41 WaveのLoopオフとSnap To Zeroの初期状態

## 原版の観測

O。SfxCowのWaveタブでは、Loopはオフ。上段のForward／Loop and Release、Start 0・End 63,867・Length 63,868とLockが灰色で、下段のSelectionは0／0／1、Lockは操作可能。波形はZoom 1:64で、全波形の両端は緑と青の破線。未選択の波形面を右クリックするとSnap To Zeroがチェック済みで、Set Loop From SelectionとFind Best Loop End From Selectionが灰色。Propertiesの右列にF11がある。[Wave Properties](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-04-wave-properties-off.jpg) · [右クリックメニュー](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-05-menu-no-selection.jpg)

## macOS Release版の変更と照合

L。配布版のSfxCow.wvpを既存の比較Projectの複製に入れた。44.1 kHz、16-bit、mono、63,868サンプルで、`wsmp`／`smpl` のループ件数はともに0。macOS 15.6.1、Retina 2倍、子窓を最大化して比較した。修正前から上段の値と無効状態、Snap To Zeroの初期チェック、両ループコマンドの灰色表示が一致していた。1280 ptではZoom 1:64で全波形と両破線を表示し、900 ptでは同倍率のまま右側をスクロールできる。[配布素材の来歴](ui-fidelity-uif-05-34-2026-11-14.md) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-05-41/before-properties.jpg) · [修正前のメニュー](../../local/evidence/ui-fidelity/UIF-05-41/before-menu.jpg) · [900 ptの波形](../../local/evidence/ui-fidelity/UIF-05-41/narrow-wave.jpg)

L。下段に独立したSelection Lockを追加し、Waveを開いた直後はオフにした。オンにするとLengthとスピンを無効にし、StartまたはEndの編集で長さを保って両端を移動する。固定中に波形の別の範囲をドラッグすると、解放後はその位置のカーソルになる。1280 ptの試行ではSelection 0〜64のStartをスピンで1増やし、End 65とLength 65を確認した。続けて別の範囲をドラッグし、39,040のカーソルと赤い範囲の解除を確認した。900 ptでもLockのオン・オフとLengthの無効化を確認した。この操作状態はWaveエディターが保持する。[Selection欄の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L2263) · [固定中の長さ](../../local/evidence/ui-fidelity/UIF-05-41/main-locked.jpg) · [ドラッグ解放後](../../local/evidence/ui-fidelity/UIF-05-41/main-locked-drag.jpg) · [900 ptのLock](../../local/evidence/ui-fidelity/UIF-05-41/narrow-locked.jpg)

L。波形メニューのPropertiesにF11を表示した。1280 ptでは右クリックからPropertiesを選び、900 ptではF11でシート、Shift+F10で波形メニューを開いた。両幅でSnap To Zeroにチェックが付き、両ループコマンドは灰色。900 ptでは右クリックのメニューを採取できず、キー操作で照合した。MacのメニューにはWave ToolsとClear Sample Loopがあり、原版のFade、Resample、Insert Silence、Set Decompressed Start At Cursorは並ばない。Clone Loopは原版画像で黒字、Macではループがないため灰色。PropertiesにはmacOSの浮動ウィンドウ枠がある。[1280 ptのメニュー](../../local/evidence/ui-fidelity/UIF-05-41/main-menu.jpg) · [900 ptのメニュー](../../local/evidence/ui-fidelity/UIF-05-41/narrow-key-menu.jpg) · [修正後のProperties](../../local/evidence/ui-fidelity/UIF-05-41/narrow-properties.jpg)

Loopオフのプロパティとメニューの初期状態を修正して受入。WVPを無変更保存し、終了時にProjectの確認で検証用の未保存状態を破棄した。両幅ともWVP、両SGP、PROは入力と全バイト一致し、PCMとループ0件を独立に照合した。ReleaseビルドとCTest 145件が成功した。音声試験は実施していない。[独立検証](../../local/evidence/ui-fidelity/UIF-05-41/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-41/ctest-release.log)
