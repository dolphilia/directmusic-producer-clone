# UIF-07-90 Sineの選択枠内に見える青いLinearをクリック

## 原版と比較条件

O。図09（1280×752 px）では、Sineを選んでから、その選択枠内に青いLinearの塗りだけが見える (455,380) をクリックしてもSineが選ばれた。Sineの赤い塗りと黒いハンドルが残り、時刻線はx=455、Elapsedは0.000秒、Offsetは1.159秒。モデルレスの `Echo1-WetDryMix Properties` は `Curve(s)`、開始 `1:2:1:-34`、終了 `1:3:4:-47`、Duration `0:1:3:-13`、78.750→16.250、Sineを示す。原版の再クリックとキー入力先は未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図09](../../legacy/windows/docs/analysis/original-gui/figures/paramf-09-blue-wedge-hit.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#重なり全選択と一括反転) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-90/original.sha256)

D・L。UIF-07-87で保存した幅別Projectを複製し、macOS 15.6.1・Retina 2×のReleaseを `--open` と幅別の設定で起動した。SfxAlarmを最大化して横ズームを5回押し、WetDryMixの左側でLinear、2本の塗りの重なりでSineを選んでF11でPropertiesを開いた。900 ptでは比較用の設定だけで窓を曲線の下に置き、操作点を出した。1280 ptの修正前Releaseでは、(882,752) 付近の青いLinearをクリックして再クリックするとLinearが赤くなり、PropertiesもLinearに切り替わった。[比較入力の来歴](ui-fidelity-uif-07-87-2026-11-17.md#切替と保存の照合) · [1280 ptの修正前](../../local/evidence/ui-fidelity/UIF-07-90/baseline-blue-click-detail.png) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-07-90/baseline-blue-sheet.txt)

## 修正と再照合

I。Echo曲線の選択枠の座標を描画とクリック判定で共有した。左クリックが曲線の塗りを捉え、その点が同じレーンの単独選択中の曲線の枠内にもある場合、その枠内の曲線も候補に含めて、開始が後の曲線を選ぶ。図07〜09で観測した選択と、塗りのない位置での選択解除を両立するためのMac側の実装判断で、原版の全ての重なりでの優先順位は未確定。[選択枠の計算](../../apps/desktop/src/editors/Timeline.cpp#L3845) · [クリック判定](../../apps/desktop/src/editors/Timeline.cpp#L6095)

L。両幅とも、青いLinearだけの位置の初回クリックと再クリックで赤いSine、黒い選択枠とハンドル、青いLinearを確認した。時刻線はx=882〜883 Retina pxの1783 ticks、Elapsedは0.000秒、Offsetは1.160秒で原版より1 ms長い。次にTimelineのフォーカスでOption＋右を押すと1784 ticksへ進んだ。開いたままのPropertiesを前に出し、同じ `Curve(s)`、開始 `1:2:1:-34`、78.750→16.250、Sineを確認した。比較用ProjectのSine終点が2066 ticksのため、終了は原版より1 tick後ろ、Durationは1 tick長い。交差部の点線と窓の外観にも差が残る。[1280 ptのクリック](../../local/evidence/ui-fidelity/UIF-07-90/wide-blue-click-detail.png) · [900 ptのクリック](../../local/evidence/ui-fidelity/UIF-07-90/narrow-blue-click-detail.png) · [900 ptの再クリック](../../local/evidence/ui-fidelity/UIF-07-90/narrow-blue-repeat-detail.png) · [Properties](../../local/evidence/ui-fidelity/UIF-07-90/narrow-blue-sheet.jpg) · [Timelineのキー入力](../../local/evidence/ui-fidelity/UIF-07-90/narrow-key-focus.txt)

L・D。両幅で図07のLinear単独選択と図08の重なりでのSine選択を再確認した。1280 ptではSineの枠内でどちらの塗りにも触れない位置をクリックし、両方が青に戻ることも確認した。操作前後と終了後で各21ファイルのハッシュと更新時刻が一致し、SGPの2曲線と空のFeedback、Project参照20件を確認した。修正して受入。追試の9/38図を目視。Release CTest 145件成功。[重なりでの選択](../../local/evidence/ui-fidelity/UIF-07-90/narrow-sine-selected-detail.png) · [空白での解除](../../local/evidence/ui-fidelity/UIF-07-90/wide-blank-control-detail.png) · [画像・保存値・ファイルの検証](../../local/evidence/ui-fidelity/UIF-07-90/verification.json) · [検証スクリプト](../../local/evidence/ui-fidelity/UIF-07-90/verify.py) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-90/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-90/ctest-release.log)
