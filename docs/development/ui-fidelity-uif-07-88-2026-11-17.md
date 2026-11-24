# UIF-07-88 Linearの左側をクリックして単独選択

## 原版と比較条件

O。図07（1280×752 px）では、Sineの開始より左の (326,406) をクリックするとLinearに赤い塗りと黒い選択枠が付き、重なった塗りは赤になる。Sineの青は赤い塗りの上側と右側に見える。時刻線はx=326でOffset 0.337秒。モデルレスの `Echo1-WetDryMix Properties` は `Curve(s)`、開始 `1:1:3:17`、終了 `1:3:3:8`、Duration `0:2:0:-9`、25.000→59.000、Linearを表示する。原版のフォーカスは図から確定できない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図07](../../legacy/windows/docs/analysis/original-gui/figures/paramf-07-linear-only.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#重なり全選択と一括反転) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-88/original.sha256)

D・L。UIF-07-87で保存した幅別Projectを独立したコピーにして、macOS 15.6.1・Retina 2×のReleaseで開いた。SfxAlarmを最大化して横ズームを5回押し、Feedbackは空、WetDryMixは青い2曲線で復元された。Sineを選んでF11を押し、曲線Propertiesを開いたまま本体画像上の (641,806) 付近のLinearだけがある塗りをクリックした。修正前もPropertiesはLinearに切り替わった。重なりでは後から描いた青いSineが、赤いLinearの塗りと黒いハンドルを覆った。[比較入力の来歴](ui-fidelity-uif-07-87-2026-11-17.md#切替と保存の照合) · [再読込した2曲線](../../local/evidence/ui-fidelity/UIF-07-88/narrow-opened.jpg) · [修正前の重なり](../../local/evidence/ui-fidelity/UIF-07-88/baseline-linear-click-detail.png) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-07-88/baseline-linear-sheet.txt)

## 修正と再照合

I・L。既存の位置判定を使い、単独選択したEcho曲線の塗り、枠、ハンドルを手前に描いた。両幅で既存Sineを選んだ赤い表示からLinearだけを選ぶと、重なった塗りの採取点 (749,809) は青から赤へ変わり、黒いハンドルが見えた。青いSineは赤い塗りの上側と右側に残った。原版とMacの間には横倍率、交差部分の点線、窓の位置・枠に差がある。[曲線を描く順序](../../apps/desktop/src/editors/Timeline.cpp#L4099) · [1280 ptの修正後](../../local/evidence/ui-fidelity/UIF-07-88/wide-linear-click-detail.png) · [900 ptの修正後](../../local/evidence/ui-fidelity/UIF-07-88/narrow-linear-click-detail.png) · [900 ptの選択前](../../local/evidence/ui-fidelity/UIF-07-88/narrow-sine-selected-detail.png)

L。時刻線はx=642〜643 Retina pxの519 ticks、Offset 0.337秒。TimelineのフォーカスでOption＋右を押すと520 ticksへ進んだ。ViewメニューでPropertiesがオンであることを確認し、表示中の391×200 ptの窓でLinearを確認した。開始401、終了1928、Duration 1527 ticks、25.000→59.000は原版と一致した。[PropertiesがオンのViewメニュー](../../local/evidence/ui-fidelity/UIF-07-88/narrow-modeless.txt) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-88/narrow-linear-sheet.jpg) · [1280 ptの値](../../local/evidence/ui-fidelity/UIF-07-88/wide-linear-sheet.txt) · [Timelineのキー入力](../../local/evidence/ui-fidelity/UIF-07-88/narrow-key-focus.txt)

L・D。選択前後と保存せず終了した後で両幅の各21ファイルのハッシュと更新時刻を照合した。RIFFのLinearとSine、展開済みの空のFeedback、参照20件を保持した。修正して受入。追試の7/38図を目視。Release CTest 145件成功。[保存値・画像・ファイルの検証](../../local/evidence/ui-fidelity/UIF-07-88/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-88/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-88/ctest-release.log)
