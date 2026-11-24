# UIF-07-87 Sineをクリックして個別Propertiesへ切替

## 原版と比較条件

O。図06（391×200 px）では、描画直後のトラックPropertiesを開いたままSineをクリックすると `Echo1-WetDryMix Properties` へ切り替わる。タブは `Curve(s)` の1つ。Start Timeは `1:2:1:-34`、End Timeは `1:3:4:-47`、Durationは `0:1:3:-13`、端点値は `78.750 → 16.250`、TypeはSine。反転ボタン2個と下端のStart From Currentの一部が見える。切り出し画像からはクリック座標、シートの絶対位置、フォーカスは確認できない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図06](../../legacy/windows/docs/analysis/original-gui/figures/paramf-06-sine-sheet.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#同じストリップに2本描く) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-87/original.sha256)

D・L。UIF-07-82の追試用Projectを両幅に複製し、macOS 15.6.1・Retina 2×のReleaseを独立プロセスで起動。SfxAlarmを最大化して横ズームを5回押し、`Snap To > None` で2本目を描画した。直後のF11では両幅とも `Parameter Control Track Properties` のGroup 1が開いた。[追試用Projectの出自](ui-fidelity-uif-07-82-2026-11-17.md#原版と追試用project) · [描画直後のF11](ui-fidelity-uif-07-86-2026-11-17.md#修正と照合) · [1280 ptの切替前](../../local/evidence/ui-fidelity/UIF-07-87/wide-track.jpg) · [900 ptの切替前](../../local/evidence/ui-fidelity/UIF-07-87/narrow-track.jpg)

## 切替と保存の照合

L。シートを開いたまま、両幅でSineの赤い塗りの内側（本体のRetina画像上の (734,744)）を一度クリックした。Sineは赤、Linearは青で、黒い選択枠とハンドルを確認した。時刻線は734から1007 ticks（Offset 0.655秒）へ移り、TimelineのフォーカスでOption＋右を押すと1008 ticksへ進んだ。ViewメニューではPropertiesがオンで、曲線用に変わった窓をクリックして表示を採取した。Macはトラック用と曲線用に窓の位置を記憶し、今回の空の設定では曲線用の窓が左下へ移った。原版での移動は未観測。[1280 ptの選択](../../local/evidence/ui-fidelity/UIF-07-87/wide-sine-click-detail.png) · [900 ptの選択](../../local/evidence/ui-fidelity/UIF-07-87/narrow-sine-click-detail.png) · [PropertiesがオンのViewメニュー](../../local/evidence/ui-fidelity/UIF-07-87/narrow-modeless.txt) · [Timelineのキー入力](../../local/evidence/ui-fidelity/UIF-07-87/narrow-key-focus.txt)

L。両幅とも391×200 ptの窓で、`Echo1-WetDryMix Properties`、`Curve(s)`、`1:2:1:-34 → 1:3:4:-46`、Duration `0:1:3:-12`、`78.750 → 16.250`、Sineを確認。時刻枠の左端21、上辺66、下辺144は原版の論理座標と一致した。開始、端点値、形状は原版と一致し、終了とDurationは保存値に対応する1 tickの差がある。ネイティブタイトルバー、文字、ボタン、枠の階調には差がある。[1280 ptの曲線Properties](../../local/evidence/ui-fidelity/UIF-07-87/wide-curve.jpg) · [900 ptの曲線Properties](../../local/evidence/ui-fidelity/UIF-07-87/narrow-curve.jpg) · [時刻と端点値](../../local/evidence/ui-fidelity/UIF-07-87/narrow-curve.txt)

L・D。選択前後の幅別21ファイルは内容と更新時刻が一致した。両幅でSave Projectを実行し、SfxAlarm.sgpがUIF-07-86の保存物と全バイト一致することを確認した。展開済みの空のFeedback、既存Linear（401〜1928 ticks、25.000→59.000）、追加Sine（734〜2066 ticks、78.750→16.250）、参照20件と他19ファイルを照合した。現行実装で受入。追試の6/38図を目視。Release CTest 145件成功。[選択直前の一覧](../../local/evidence/ui-fidelity/UIF-07-87/narrow-before-select-files.json) · [選択直後の一覧](../../local/evidence/ui-fidelity/UIF-07-87/narrow-after-select-files.json) · [保存値と画面の検証](../../local/evidence/ui-fidelity/UIF-07-87/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-87/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-87/ctest-release.log)
