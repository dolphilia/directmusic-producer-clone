# UIF-07-68 曲線選択時のEcho1-WetDryMix Properties

## 原版と比較入力

O。図49（1280×752 px）を目視した。展開行で赤いSineを選択すると、開いていたモデルレスが `Echo1-WetDryMix Properties` に追従する。図の窓は391×200 pxで、`Curve(s)` 1タブ。上段にStart Time、End Time、DurationとBar・Beat・Grid・Tickの4列。下段にStart Value、End Value、Type、反転ボタンがあり、窓下端にStart From Currentが一部見える。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図49](../../legacy/windows/docs/analysis/original-gui/figures/param-49-curve-sheet.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#展開曲線の入力properties) · [原版の窓の拡大](../../local/evidence/ui-fidelity/UIF-07-68/original-pane.png) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-68/original.sha256)

L・D。UIF-07-67で保持した幅別Projectを複製し、macOS 15.6.1、Retina 2×のReleaseを独立した設定で起動した。File > Open Projectで開いたSfxAlarmを最大化し、Group 1のWetDryMixを展開して横ズームを5回押した。修正前の選択表示は410×410 ptの `Parameter Curve Properties` で、4タブと連結した時刻入力、tick数のDurationがあった。赤い選択とモデルレスの追従は修正前から確認できた。[比較入力](ui-fidelity-uif-07-67-2026-11-17.md#保存別起動と判定) · [修正前の曲線Properties](../../local/evidence/ui-fidelity/UIF-07-68/before-click-pane.jpg)

## 曲線の選択と表示

I・L。Timelineで解決したエフェクト名とパラメーター名を使い、音楽時刻のEcho曲線を1タブの専用表示に切り替える。既存の数値欄とスピンを使い、時刻を拍子に従って4列に分け、最寄りGridからの符号付きTickを表示する。値は小数3桁で表示する。初期の391×200 ptではStart From Currentの上端が見える。スクロールまたは窓の拡大で下端の設定へ進める作りにし、従来のNeutral Valueも配置した。Echoの時計時刻欄、各形状の選択と反転、Start From Currentの原版での操作は後続。[時刻と値の実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L4173) · [対象名の解決](../../apps/desktop/src/editors/Timeline.cpp#L3845)

L。1280 ptと900 ptで、トラック側を選んでF11で開いた窓を表示したまま、Sineの塗りの内側を選択した。ViewメニューでPropertiesがオンのままで、窓のタイトルとタブが切り替わった。タイムラインには赤い塗りと黒枠・ハンドルが現れた。時刻枠の左端x=21、上辺y=66と下辺y=144、4列の左端x=112、175、240、304 ptは原版画像の座標と一致した。Duration欄の上端は1論理単位の差。文字、ボタンの塗り、タイトルバーに差がある。Macの選択時の赤い時刻線は曲線開始に置かれ、図49では曲線の内側にある。[1280 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-68/wide-curve.jpg) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-68/narrow-curve.jpg) · [選択中のTimeline](../../local/evidence/ui-fidelity/UIF-07-68/narrow-selected-detail.png) · [モデルレスの表示状態](../../local/evidence/ui-fidelity/UIF-07-68/narrow-modeless-selected.txt)

L。両幅で前回の保存値に対応するStart Time `1:1:3:25`、End Time `1:3:2:-40`、Duration `0:1:3:-65`、値 `27.160 → 75.309` とSineを確認した。End Time Tickへの未確定入力をEscで取り消した。900 ptでは上矢印で終了のTickが `-40 → -39`、DurationのTickが `-65 → -64` へ進み、文書Undoで両方を復元した。ヘッダーを選び直すと曲線が青に戻り、窓は `Parameter Control Track Properties` とGroup 1に追従した。閉じるボタンとF11で閉じた後は、両幅ともOption＋右でTimelineが1 tick進んだ。[時刻のステップ](../../local/evidence/ui-fidelity/UIF-07-68/narrow-end-step.txt) · [Undo後の値](../../local/evidence/ui-fidelity/UIF-07-68/narrow-end-undo.txt) · [トラック選択直後](../../local/evidence/ui-fidelity/UIF-07-68/narrow-return-detail.png) · [Timelineフォーカス](../../local/evidence/ui-fidelity/UIF-07-68/narrow-focus.txt)

## 保存値と判定

L・D。終了後の幅別Projectは21ファイルの内容と更新時刻が入力と一致した。RIFFでGroup 1、PChannel 11、Sine 1件（409〜1688 ticks、27.16049〜75.30865）、Wave、埋め込みAudioPathとProject参照20件を照合した。修正して受入。Parameter Control資料の20/33図を目視した。ReleaseビルドとCTest 145件に成功。次は図50のType一覧を照合する。[配置とRIFFの検証](../../local/evidence/ui-fidelity/UIF-07-68/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-68/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-68/ctest-release.log)
