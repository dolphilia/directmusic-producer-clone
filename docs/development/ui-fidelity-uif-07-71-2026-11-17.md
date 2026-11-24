# UIF-07-71 Flip HorizontalによるLinearの端点値の交換

## 原版と比較入力

O。図52（1280×752 px）を目視した。Flip Horizontal直後の `Echo1-WetDryMix Properties` では、Start ValueとEnd Valueが `75.000 → 26.250` に入れ替わる。TypeはLinear、時刻は `1:1:3:17 → 1:3:2:-45`。赤い上辺は右下がりの直線になり、黒い選択枠とハンドルが残る。ボタンには点線のフォーカス枠がある。この操作直後の原版ファイルは未入手。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図52](../../legacy/windows/docs/analysis/original-gui/figures/param-52-flip-horizontal.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#形状反転端点と移動) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-71/original.sha256)

L・D。UIF-07-70でLinearを保存した幅別Projectを複製し、macOS 15.6.1、Retina 2×のReleaseで個別設定を使った。File > Open ProjectでSfxAlarmを開いて最大化し、WetDryMixを展開して横ズームを5回押した。比較入力の時刻は `1:1:3:25 → 1:3:2:-40`、Durationは `0:1:3:-65`、値は `27.160 → 75.309`。[比較入力の来歴](ui-fidelity-uif-07-70-2026-11-17.md#保存別起動と判定) · [入力の上り勾配](../../local/evidence/ui-fidelity/UIF-07-71/wide-selected-timeline-detail.png)

## 反転直後の表示と操作

I・L。1280 ptはFlip Horizontalをクリックし、900 ptはTabでボタンに移動してSpaceを押した。両幅でStart ValueとEnd Valueが `75.309 → 27.160` に入れ替わり、ボタンにフォーカスがあった。時刻欄、Duration、Linear、選択枠とハンドルを保持した。Retina画像の9列で測った赤の上辺は画面の右下へ進み、採取点の両端を結ぶ直線との差は最大0.58 pxだった。時刻線はMacでは曲線開始、原版図では曲線内にある。枠線とボタンの描画は近似。[1280 ptの反転直後](../../local/evidence/ui-fidelity/UIF-07-71/wide-flipped.jpg) · [900 ptのフォーカス](../../local/evidence/ui-fidelity/UIF-07-71/narrow-flipped.txt) · [反転直後の曲線](../../local/evidence/ui-fidelity/UIF-07-71/narrow-flipped-timeline-detail.png) · [端点交換の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L6743)

## 保存・別起動と判定

L・D。両幅でFile > Save Projectを使って保存し、別プロセスで開き直した。Linear、交換後の値、赤い下降線を復元した。RIFFの差は `prcc` にある2つのfloat欄の交換だけ。値は `75.30864715576172 → 27.160491943359375`、時刻は409〜1688 ticks。幅別のSGPはバイト一致した。PROのSfxAlarm更新時刻が更新され、参照20件と他19ファイルの内容・更新時刻を保持した。Waveと埋め込みAudioPathも照合した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-71/wide-reopen-flipped-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-71/narrow-reopen-flipped-detail.png) · [RIFFと表示の検証](../../local/evidence/ui-fidelity/UIF-07-71/verification.json)

L。別起動のPlay From Startは両幅とも48 kHzのCore Audio callbackでWaveを70,235フレーム生成し、約1.463秒で自然終了した。Echo1のParameter Controlは現行再生で未対応と通知された。[1280 ptのcallback](../../local/evidence/ui-fidelity/UIF-07-71/wide-reopen-monitor.json) · [900 ptのcallback](../../local/evidence/ui-fidelity/UIF-07-71/narrow-reopen-monitor.json) · [未対応の通知](../../local/evidence/ui-fidelity/UIF-07-71/narrow-reopen-play.txt)

初回の1280 pt試験で前回の検証用コピーを開いて保存し、SGP・PROと一部の画面証拠を上書きした。作業前の複製から前回の内容と更新時刻を復元し、画面を別コピーで再採取した。前回の検証結果と一致した。今回の判定には、今回の専用コピーを選んだことをファイル選択画面で確認してから実施した試験を使った。[前回の復元記録](ui-fidelity-uif-07-70-2026-11-17.md#保存別起動と判定) · [今回の1280 pt入力](../../local/evidence/ui-fidelity/UIF-07-71/wide-file-selection.txt)

現行実装で受入。Parameter Control資料の23/33図を目視した。Release CTest 145件に成功。次は図53のFlip Verticalを照合する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-71/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-71/ctest-release.log)
