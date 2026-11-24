# UIF-07-72 Flip VerticalによるLinearの端点値の上下反転

## 原版と比較入力

O。図53（1280×752 px）を目視した。Flip Vertical直後の `Echo1-WetDryMix Properties` では、原版の `75.000 → 26.250` に対して各端点が100から元の値を引いた `25.000 → 73.750` になった。TypeはLinear、時刻は `1:1:3:17 → 1:3:2:-45`。赤い上辺が右上がりの直線になり、黒枠とハンドルが見える。ボタンには点線のフォーカス枠がある。この操作直後の原版ファイルは未入手。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図53](../../legacy/windows/docs/analysis/original-gui/figures/param-53-flip-vertical.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#形状反転端点と移動) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-72/original.sha256)

D・L。UIF-07-71で下降するLinearを保存した幅別Projectを複製した。macOS 15.6.1、Retina 2×のReleaseを個別設定で起動し、File > Open Projectでケース専用コピーのパスを確認して開いた。SfxAlarmを最大化してWetDryMixを展開し、横ズームを5回押した。入力の時刻は `1:1:3:25 → 1:3:2:-40`、Durationは `0:1:3:-65`、値は `75.309 → 27.160`。[比較入力の来歴](ui-fidelity-uif-07-71-2026-11-17.md#保存別起動と判定) · [1280 ptのファイル選択](../../local/evidence/ui-fidelity/UIF-07-72/wide-file-selection.txt) · [入力の下降線](../../local/evidence/ui-fidelity/UIF-07-72/wide-selected-timeline-detail.png)

## 反転直後の表示と操作

I・L。1280 ptはFlip Verticalをクリックし、900 ptはTabでボタンに移動してSpaceを押した。両幅で端点表示が `24.691 → 72.840` になり、ボタンにフォーカスがあった。時刻、Duration、Linear、黒い選択枠とハンドルを保持した。Retina画像の9列で測った赤の上辺は右上がりで、採取点の両端を結ぶ直線との差が最大0.62 pxだった。Macの時刻線は曲線開始にあり、原版図では曲線の内側にある。枠線とボタンの描画は近似。[1280 ptの反転直後](../../local/evidence/ui-fidelity/UIF-07-72/wide-flipped.jpg) · [900 ptのフォーカス](../../local/evidence/ui-fidelity/UIF-07-72/narrow-flipped.txt) · [上昇する直線](../../local/evidence/ui-fidelity/UIF-07-72/narrow-flipped-timeline-detail.png) · [上下反転の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L6743)

## 保存・別起動と判定

L・D。両幅でFile > Save Projectから保存し、別プロセスで開き直した。Linear、反転後の値と赤い上辺を復元した。RIFFは `prcc` の2つのfloat欄だけが変わり、各入力値を100から引いて単精度で格納した `24.69135284423828 → 72.83950805664062` と一致した。時刻は409〜1688 ticks。両幅のSGPはバイト一致し、PROはSfxAlarmの更新時刻を更新した。参照20件と他19ファイルの内容・更新時刻、Wave、埋め込みAudioPathを保持した。複製元の計42ファイルも作業前の内容と更新時刻に一致した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-72/wide-reopen-flipped-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-72/narrow-reopen-flipped-detail.png) · [RIFF・描画・参照の検証](../../local/evidence/ui-fidelity/UIF-07-72/verification.json) · [複製前のハッシュ](../../local/evidence/ui-fidelity/UIF-07-72/previous-inputs.json)

L。Play From Startは両方の別起動で48 kHzのCore Audio callbackにWaveを70,235フレーム生成し、約1.463秒で自然終了した。Echo1のParameter Controlは現行再生で未対応と通知された。[1280 ptのcallback](../../local/evidence/ui-fidelity/UIF-07-72/wide-reopen-monitor.json) · [900 ptのcallback](../../local/evidence/ui-fidelity/UIF-07-72/narrow-reopen-monitor.json) · [再生中の通知](../../local/evidence/ui-fidelity/UIF-07-72/narrow-reopen-play.txt)

現行実装で受入。Parameter Control資料の24/33図を目視した。Release CTest 145件に成功。次は図54の右上ハンドル操作を照合する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-72/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-72/ctest-release.log)
