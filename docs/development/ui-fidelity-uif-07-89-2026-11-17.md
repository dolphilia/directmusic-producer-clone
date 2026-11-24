# UIF-07-89 重なった塗りをクリックしてSineを選択

## 原版と比較条件

O。図08（1280×752 px）では、Linearの選択中に2本の塗りが重なる (383,405) をクリックすると、Sineが赤くなって黒い選択枠とハンドルが付き、Linearは青になる。操作記録では同じ点を再クリックしてもSineが選ばれた。時刻線はx=383、Elapsedは0.000秒、Offsetは0.701秒。モデルレスの `Echo1-WetDryMix Properties` は `Curve(s)`、開始 `1:2:1:-34`、終了 `1:3:4:-47`、Duration `0:1:3:-13`、78.750→16.250、Sineを表示する。クリック後のキー入力先は図から確定できない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図08](../../legacy/windows/docs/analysis/original-gui/figures/paramf-08-overlap-hit.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#重なり全選択と一括反転) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-89/original.sha256)

D・L。UIF-07-87で保存した幅別Projectを独立したコピーにし、macOS 15.6.1・Retina 2×のReleaseを1280 ptと900 ptで個別に起動した。各Projectを開き、SfxAlarmを最大化して横ズームを5回押した。空のFeedbackと、WetDryMixの青いLinearとSineが展開された状態で復元された。左側のLinearだけがある位置をクリックしてF11を押し、PropertiesがLinearを表示した状態で、原版の操作点に相当する両方の塗りの共通部分（本体画像の (748,804) 付近）をクリックした。[比較入力の来歴](ui-fidelity-uif-07-87-2026-11-17.md#切替と保存の照合) · [900 ptの再読込](../../local/evidence/ui-fidelity/UIF-07-89/narrow-opened.jpg) · [赤いLinear](../../local/evidence/ui-fidelity/UIF-07-89/narrow-linear-selected-detail.png) · [切替前のProperties](../../local/evidence/ui-fidelity/UIF-07-89/narrow-linear-sheet.txt)

## 重なりでの選択と判定

I・L。現行のクリック判定は、押した点が塗りに入る曲線のうち開始が後の曲線を選ぶ。この点では両幅で赤いSineに切り替わり、黒いハンドルが表示された。Linearの青は左側と右上に見えた。同じ点を再クリックしてもSineが選ばれた。交差部分に見える原版の点線と窓の位置・枠には差がある。[クリック判定](../../apps/desktop/src/editors/Timeline.cpp#L6113) · [1280 ptの切替](../../local/evidence/ui-fidelity/UIF-07-89/wide-overlap-click-detail.png) · [900 ptの切替](../../local/evidence/ui-fidelity/UIF-07-89/narrow-overlap-click-detail.png) · [900 ptの再クリック](../../local/evidence/ui-fidelity/UIF-07-89/narrow-overlap-repeat-detail.png)

L。両クリックの時刻線はx=748〜749 Retina pxの1080 ticks、Elapsedは0.000秒、Offsetは0.703秒で、横倍率の異なる原版のOffsetより2 ms長い。Timelineにフォーカスが戻り、Option＋右で1081 ticksに進んだ。ViewメニューでPropertiesがオンであることを確認した。開いたままの窓で `Curve(s)`、開始 `1:2:1:-34`、78.750→16.250、Sineが原版と一致した。終了 `1:3:4:-46` とDuration `0:1:3:-12` は、比較用ProjectのSineが2066 ticksで終わるため原版より各1 tick長い。1280 ptでは閉じるボタン、900 ptではF11で窓を閉じた。[切替直後の時刻とフォーカス](../../local/evidence/ui-fidelity/UIF-07-89/narrow-overlap-click.txt) · [PropertiesがオンのViewメニュー](../../local/evidence/ui-fidelity/UIF-07-89/narrow-modeless.txt) · [Timelineのキー入力](../../local/evidence/ui-fidelity/UIF-07-89/narrow-key-focus.txt) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-89/narrow-overlap-sheet.jpg) · [1280 ptの値](../../local/evidence/ui-fidelity/UIF-07-89/wide-overlap-sheet.txt)

L・D。選択前後と保存せず終了した後で両幅の各21ファイルのハッシュと更新時刻が一致し、SGPの2曲線、展開済みの空のFeedback、Project参照20件を確認した。現行実装で受入。追試の8/38図を目視。Release CTest 145件成功。[検証スクリプト](../../local/evidence/ui-fidelity/UIF-07-89/verify.py) · [保存値・画像・ファイルの検証](../../local/evidence/ui-fidelity/UIF-07-89/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-89/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-89/ctest-release.log)
