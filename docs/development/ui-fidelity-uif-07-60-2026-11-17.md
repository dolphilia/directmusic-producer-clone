# UIF-07-60 Echo1のWetDryMixを追加した直後の折りたたみ行

## 原版と比較入力

O。図38（1280×752 px）を目視した。`Echo1 / WetDryMix` をOKで追加した直後、Wave直下のヘッダーは `1: 11: Echo1`、時間領域の表示は `WetDryMix`。短いSegmentの右端に四角があり、罫線間は22 px。Propertiesは図に見えず、正確なWindowsのキーフォーカスは未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図38](../../legacy/windows/docs/analysis/original-gui/figures/param-38-wetdry-added.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-60/original.sha256)

D。UIF-07-59で取り消した `FarmGameProject.pro` と参照20件を幅別に複製し、個別設定のReleaseでFileメニューから開いた。SfxAlarmにはGroup 1のWaveと空のParameter Controlが各1件あり、埋め込みAudioPathのPChannel 11にEcho1がある。原版の調査用コピーとの同一性は未確認。[前回の比較入力](ui-fidelity-uif-07-59-2026-11-17.md#原版と比較入力) · [今回のファイル選択](../../local/evidence/ui-fidelity/UIF-07-60/wide-file-selection.txt)

## 表示とフォーカス

L・I。修正前はOKでモデルレスPropertiesが開き、背後に46 ptの `Parameter 0` 行が表示された。Echo対象の保存値から埋め込みAudioPathのエフェクト名を解決し、グループ番号・PChannel・エフェクト名とパラメーター名を22 ptの折りたたみ行に表示するようにした。右端の四角で開閉できる。Echoを追加するとTimelineにフォーカスを戻し、F11でPropertiesを開けるようにした。[修正前のProperties](../../local/evidence/ui-fidelity/UIF-07-60/before-after-ok.txt) · [修正前のTimeline](../../local/evidence/ui-fidelity/UIF-07-60/before-timeline.jpg) · [行の組み立て](../../apps/desktop/src/editors/Timeline.cpp#L2636) · [1280 ptでのF11](../../local/evidence/ui-fidelity/UIF-07-60/wide-properties.txt)

L。1280 ptでOKをクリックし、900 ptでEnterを押した。両幅で `1: 11: Echo1`、`WetDryMix`、右端の四角を表示し、Retina画像の罫線は496／540 pxだった。OK直後にOption＋右を押すと編集位置が `1:1:0` から `1:1:1` へ進んだ。1280 ptで四角を押すと展開し、再度押すと22 ptに戻った。字形・枠・色とSegmentの横幅の細部は近似。展開時の図39との照合とEcho曲線の描画・演奏は後続。[1280 ptの追加直後](../../local/evidence/ui-fidelity/UIF-07-60/wide-added-detail.png) · [900 ptの追加直後](../../local/evidence/ui-fidelity/UIF-07-60/narrow-added-detail.png) · [900 ptのキー入力](../../local/evidence/ui-fidelity/UIF-07-60/narrow-focus.txt)

## 保存・別起動と判定

L・D。FileからSave Projectを選び、変更対象が `SfxAlarm.sgp` であることを確認して保存した。各Projectを別プロセスで復元し、狭幅は900 ptに調整してからSfxAlarmを開いた。両幅で同じ折りたたみ行が再表示された。両幅のSGPは全バイト一致。RIFFでGroup 1の対象1件、PChannel 11のEcho1、`WetDryMix`、曲線0件を確認した。既存Waveと埋め込みAudioPathはバイト一致。PROは参照20件の順序と内容を保持し、SfxAlarmのサイズと更新時刻が更新された。残り19ファイルの内容と更新時刻は一致した。原版が保存した対象のRIFF生値との同一性は未確認。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-60/wide-reopened-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-60/narrow-reopened-detail.png) · [RIFFとファイルの検証](../../local/evidence/ui-fidelity/UIF-07-60/verification.json)

修正して受入。Parameter Control資料の12/33図を照合した。ReleaseビルドとCTest 145件に成功。次は同じ保存済みProjectで図39の展開直後を照合する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-60/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-60/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
