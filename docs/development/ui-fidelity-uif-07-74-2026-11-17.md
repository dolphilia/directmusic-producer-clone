# UIF-07-74 Linear曲線の内側から全体を移動

## 原版と比較条件

O。図55（1280×752 px）と操作表を照合した。曲線の内側を (400, 305) から (411, 309) へドラッグすると、開始・終了ともに108 ticks後ろに移り、時刻は `1:1:4:-67 → 1:3:4:-76` になった。両端値は5.000ずつ下がって `20.000 → 53.750`、Durationは `0:2:0:-9` を保った。右上がりの赤い直線と黒枠がまとまって移り、開いたPropertiesの4列に結果が表示された。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。この操作直後の原版ファイルは未入手。押下中の描画と原版のネイティブポインター形状は照合保留。[図55](../../legacy/windows/docs/analysis/original-gui/figures/param-55-move-curve.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#形状反転端点と移動) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-74/original.sha256)

D・L。UIF-07-73で右上ハンドルを編集した幅別Projectを複製した。macOS 15.6.1、Retina 2×のReleaseを個別設定で起動し、ファイル選択で専用コピーのパスを確認した。SfxAlarmの子窓を最大化し、横ズームを5回押してWetDryMixを展開した。入力は409〜1940 ticks、値は `24.691 → 58.025`、Linear。撮影条件の違いを踏まえ、論理座標差を原版と同じ右11、下4に揃えた。修正前に同じ位置でドラッグすると、Gridに丸めて開始が409から384 ticksへ戻り、両端の値は動かなかった。未保存の編集を破棄し、比較入力のハッシュと更新時刻を確認した。[比較入力の来歴](ui-fidelity-uif-07-73-2026-11-17.md#保存別起動と判定) · [修正前のドラッグ直後](../../local/evidence/ui-fidelity/UIF-07-74/wide-baseline-moved-detail.png) · [修正前のProperties](../../local/evidence/ui-fidelity/UIF-07-74/wide-baseline-moved-properties.txt)

## 修正と操作結果

I・L。展開したEcho曲線の内側には端点編集と同じプレビューと確定処理を使う。内側でのドラッグは横方向の変位をTimelineの倍率でticksに換算し、縦方向は81 ptの値範囲で換算する。両端を共通の移動量で動かし、時間と値の境界では曲線全体の移動量を制限する。ドラッグ中は四方向カーソルを採用した。解放時に元の文書改訂・選択を照合して一度の編集で確定する。[曲線編集の開始](../../apps/desktop/src/editors/Timeline.cpp#L3864) · [曲線の移動量](../../apps/desktop/src/editors/Timeline.cpp#L6642) · [解放時の編集](../../apps/desktop/src/editors/Timeline.cpp#L6838)

L。両幅でRetina画像上の (790, 605) から (812, 613) へドラッグした。開始・終了の時刻は `1:1:4:-52 → 1:3:4:-57`、値は `19.753 → 53.086`、Durationは `0:2:0:-5`。原版との差は入力と座標換算の違いを含む。赤い上辺と黒いハンドルが22×8 Retina px移り、右上がりの傾きとTimelineのフォーカスを確認した。上辺の直線からの差は、ポインター強調の外側で最大0.64 Retina px。900 ptでは開いたままのPropertiesに更新結果が表示された。Macの時刻線は移動後の曲線開始にあり、図55では曲線の内側にある。[1280 ptのドラッグ直後](../../local/evidence/ui-fidelity/UIF-07-74/wide-run-moved-detail.png) · [900 ptのドラッグ直後](../../local/evidence/ui-fidelity/UIF-07-74/narrow-run-moved-detail.png) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-74/narrow-run-moved-properties.jpg)

L。1280 ptでSegment終端の2248 ticksと値の下限0.000まで動かすと、717〜2248 ticks・`0.000 → 33.333` となり、Durationと傾きを保った。Undo一回で右11・下4の結果へ戻った。900 ptでは別操作として右上ハンドルを移動し、開始を保って終了の時刻と値だけを更新できることを確認し、Undoで比較入力へ戻してから全体を移動した。[境界のProperties](../../local/evidence/ui-fidelity/UIF-07-74/wide-run-boundary-properties.txt) · [境界確認後のUndo](../../local/evidence/ui-fidelity/UIF-07-74/wide-run-before-save.txt) · [端点ドラッグの回帰](../../local/evidence/ui-fidelity/UIF-07-74/narrow-run-endpoint-regression-properties.txt)

## 保存・別起動と判定

L・D。両幅でSave Projectを実行し、別プロセスで再読込した。RIFFは `prcc` の開始・終了の時刻と値の4欄だけが変わった。両端に115 ticks、値にそれぞれ約−4.938272が加わり、1531 ticksの長さと単精度の丸め範囲で値の幅を保持した。両幅のSGPはバイト一致し、参照20件と他19ファイル、Wave、埋め込みAudioPathを保持した。複製元42ファイルは作業前のハッシュと更新時刻に一致した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-74/wide-reopen-selected-detail.png) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-74/narrow-reopen-properties.jpg) · [RIFF・描画・参照の検証](../../local/evidence/ui-fidelity/UIF-07-74/verification.json)

L。別起動のPlay From Startは両幅で48 kHzのCore Audio callbackにWaveを70,235フレーム生成し、欠落0件で約1.463秒で自然終了した。Echo1の自動化は現行再生で未対応と通知された。修正して受入。Parameter Control資料の26/33図を目視した。Release CTest 145件成功。[再生中の通知](../../local/evidence/ui-fidelity/UIF-07-74/narrow-reopen-play.txt) · [Core Audio callback](../../local/evidence/ui-fidelity/UIF-07-74/narrow-reopen-monitor.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-74/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-74/ctest-release.log)
