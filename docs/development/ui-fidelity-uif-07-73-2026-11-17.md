# UIF-07-73 Linearの右上ハンドルによる終点の編集

## 原版と比較条件

O。図54（1280×752 px）と操作表を照合した。原版で右上ハンドルを (446, 275) から (470, 287) へ動かすと、開始の `1:1:3:17` と `25.000` を保った。終了は `1:3:2:-45` から `1:3:3:8`、値は `73.750` から `58.750`、Durationは `0:2:0:-9`。赤い上辺が右上がりの直線のまま緩くなり、黒い枠とハンドルが終点に追従した。この操作直後の原版ファイル、押下中の描画、ネイティブのポインター形状は未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図54](../../legacy/windows/docs/analysis/original-gui/figures/param-54-endpoint-drag.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#形状反転端点と移動) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-73/original.sha256)

D・L。UIF-07-72で上昇するLinearを保存した幅別Projectを複製した。macOS 15.6.1、Retina 2×のReleaseを個別設定で起動し、ファイル選択で専用コピーのパスを確認して開いた。SfxAlarmの子窓を最大化し、横ズームを5回押してWetDryMixを展開した。開始は `1:1:3:25`、値は `24.691`。終了は `1:3:2:-40`、値は `72.840`。原版とMacで右24、下12の論理座標差を揃え、開始側の不変と終了側の変化を確認した。[比較入力の来歴](ui-fidelity-uif-07-72-2026-11-17.md#保存別起動と判定) · [1280 ptの操作前](../../local/evidence/ui-fidelity/UIF-07-73/wide-run-properties.jpg) · [900 ptのファイル選択](../../local/evidence/ui-fidelity/UIF-07-73/narrow-run-file-selection.txt)

## 修正と操作結果

I・L。修正前は選択枠を描画していたが、Timelineに端点のドラッグ経路がなかった。展開したEchoの選択曲線で実際の端点を判定し、押下点と端点のずれを保って時刻と値のプレビューを描画する。時刻を有効範囲に、値を0〜100に収める。解放で既存の曲線編集に反映し、形状・フラグと反対側の端点を保つ。Escはプレビューを破棄する。端点上には既存の曲線操作と同じ十字カーソルを採用した。[修正前の上辺とハンドル](../../local/evidence/ui-fidelity/UIF-07-73/wide-baseline-selected-detail.png) · [端点の判定と描画](../../apps/desktop/src/editors/Timeline.cpp#L3846) · [解放時の編集](../../apps/desktop/src/editors/Timeline.cpp#L6820)

L。1280 ptと900 ptで曲線を選択し、右上ハンドルを画像上で (864, 542) から (912, 566) へドラッグした。開始は同じで、終了は `1:3:3:20`、値は `58.025`、Durationは `0:2:0:-5` になった。TypeはLinear。選択中の黒いハンドル、上昇する赤い直線とTimelineのフォーカスを確認した。採取した赤い上辺は端点間の直線から最大0.55 Retina pxの差だった。900 ptでは開いたままのPropertiesを前面に出し、更新された欄を確認した。1280 ptではUndo一回で旧幅、Redo一回で新しい幅に戻り、再選択後のPropertiesを採取した。Macの時刻線は曲線開始位置にある。[1280 ptのドラッグ直後](../../local/evidence/ui-fidelity/UIF-07-73/wide-run-dragged-from-main-detail.png) · [900 ptのドラッグ直後](../../local/evidence/ui-fidelity/UIF-07-73/narrow-run-dragged-detail.png) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-73/narrow-run-committed-properties.jpg) · [Undo](../../local/evidence/ui-fidelity/UIF-07-73/wide-run-undo-detail.png) · [Redo](../../local/evidence/ui-fidelity/UIF-07-73/wide-run-redo-detail.png)

## 保存・別起動と判定

L・D。両幅でSave Projectを実行し、別プロセスでPropertiesと曲線を復元した。RIFFは `prcc` の終了時刻と終了値の2欄だけが変わった。開始409 ticks、終了1688 → 1940 ticks、終了値 `72.83950805664062 → 58.02469253540039`。24 ptと12 ptを現行の横倍率と81 ptの値範囲で換算した値に一致し、両幅のSGPはバイト一致した。参照20件と他19ファイル、Wave、埋め込みAudioPathを保持した。複製元42ファイルは作業前のハッシュと更新時刻に一致した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-73/wide-reopen-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-73/narrow-reopen-properties.jpg) · [RIFF・描画・参照の検証](../../local/evidence/ui-fidelity/UIF-07-73/verification.json)

L。別起動のPlay From Startは両幅で48 kHzのCore Audio callbackにWaveを70,235フレーム生成し、欠落0件で約1.463秒で自然終了した。Echo1の自動化は現行再生で未対応と通知された。修正して受入。Parameter Control資料の25/33図を目視した。Release CTest 145件成功。[再生中の通知](../../local/evidence/ui-fidelity/UIF-07-73/narrow-reopen-play.txt) · [Core Audio callback](../../local/evidence/ui-fidelity/UIF-07-73/narrow-reopen-monitor.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-73/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-73/ctest-release.log)
