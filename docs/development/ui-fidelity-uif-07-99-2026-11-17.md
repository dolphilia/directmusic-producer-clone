# UIF-07-99 Sineの終了端を値領域の下端付近に移動

## 原版と比較条件

O。図18（1280×752 px）ではSineの終了端を (497,389) から (493,413) にドラッグしている。終了位置は `1:3:4:61`（2173 ticks）、Durationは `0:1:3:95`（1439 ticks）、終了値は0.000。開始 `1:2:1:-34` と78.750、Type Sineは図17と同じ。赤いSineが値領域の下端に到達し、青いLinearが重なって見える。時刻線は押下位置のx=497、Offsetは1.427秒。図と操作記録は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。図18単独の保存値は画面と本文で照合した。[図18](../../legacy/windows/docs/analysis/original-gui/figures/paramf-18-end-zero.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control-followup.md#単独ハンドルの境界) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-99/original.sha256)

D・L。UIF-07-98の幅別Projectを独立に複製し、macOS 15.6.1のRetina 2×で前回と同じReleaseを実行した。SfxAlarmを最大化し、横ズームを5回押してSineを選び、Curve(s)を開いた。900 ptのPropertiesは試験用の設定で曲線より下に置いた。両幅で原版と同じ左4 pt、下24 ptのドラッグを行った。値領域の下端をRetina画像でy=824と読み、下端の2 pt上で解放するよう (960,772) から (952,820) に動かした。[比較入力の来歴](ui-fidelity-uif-07-98-2026-11-17.md#修正と再照合) · [1280 ptの操作前](../../local/evidence/ui-fidelity/UIF-07-99/wide-armed-detail.png)

## ドラッグ、履歴、別起動の照合

L。両幅で赤いSineの右端が下端に着き、青いLinearと開始端を保持した。確定直後の時刻線は押下位置（Retina画像でx=960〜961）、Offsetは原版と同じ1.427秒だった。Curve(s)は開始 `1:2:1:-34` と78.750、終了 `1:3:4:59`（2171 ticks）と0.000、Duration `0:1:3:93`（1437 ticks）、Type Sineを表示した。原版は図17から39 ticks短くなり、Mac版は42 ticks短くなった。操作前のMac版の終了は原版より1 tick後ろにあり、操作後の終了とDurationは各2 ticks早い。同じ論理距離での照合としてこの差を記録する。原版とMac版では時間領域の横寸法、交差部の点線、Properties窓の装飾にも差がある。[1280 ptの解放後](../../local/evidence/ui-fidelity/UIF-07-99/wide-released-detail.png) · [900 ptの解放後](../../local/evidence/ui-fidelity/UIF-07-99/narrow-released-detail.png) · [900 ptのProperties](../../local/evidence/ui-fidelity/UIF-07-99/narrow-released-sheet.txt)

L・D。Editメニューの `Undo Parameter Curve Properties` を確認し、Ctrl＋Zで終了2213 ticks・30.000、Ctrl＋Yで2171 ticks・0.000に戻した。Save Fileの前は21ファイルが入力と一致し、保存後は `SfxAlarm.sgp` のSineの終了時刻と終了値の2欄だけが変わった。両幅のSGPはバイト一致し、Projectの参照20件と他20ファイルを保持した。終了時に出たProject側の保存確認では一時変更を破棄し、保存済みSGPを保持した。別起動では2曲線が青く表示され、Sineの選択後に同じ値を復元した。[Undo後のProperties](../../local/evidence/ui-fidelity/UIF-07-99/narrow-undo-sheet.txt) · [Redo後のProperties](../../local/evidence/ui-fidelity/UIF-07-99/narrow-redo-sheet.txt) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-99/narrow-reopened-detail.png) · [画像と保存値の検証](../../local/evidence/ui-fidelity/UIF-07-99/verification.json)

L。各幅で保存したSGPを別プロセスの診断で直接読み込み、48 kHzのCore Audio callbackでWave出力、停止後の無音、再演奏を確認した。現行の再生ではEchoのParameter Controlが未対応のため、Echoの音響変化は未照合。現行実装で受入。追試資料は18/38図を目視済み。Release CTestは145件成功。[1280 ptのcallback](../../local/evidence/ui-fidelity/UIF-07-99/wide-document-audio.json) · [900 ptのcallback](../../local/evidence/ui-fidelity/UIF-07-99/narrow-document-audio.json) · [Parameter Controlの再生対応](../../modules/formats/src/param_control.cpp#L389) · [検証スクリプト](../../local/evidence/ui-fidelity/UIF-07-99/verify.py) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-99/ctest-release.log)

## 証拠の再採取

後続のUIF-07-100で一部の生画像、画面ログ、ファイル計測記録が上書きされた。元と同じUIF-07-98の幅別入力とReleaseから、独立したコピーで両幅の操作、Undo／Redo、保存、別起動を再実行し、上書きされた証拠を再採取した。再採取の保存SGPは元の保存物とバイト一致し、検証スクリプトの出力も元の検証結果と一致した。生画像と画面ログ、およびファイル計測記録は再実行時の採取物。保存済みの元Project、当初の起動記録、検証結果、切り出し画像、音声診断記録は当初の証拠として保持している。[1280 ptの再採取起動](../../local/evidence/ui-fidelity/UIF-07-99/recapture/wide-run.args) · [900 ptの再採取起動](../../local/evidence/ui-fidelity/UIF-07-99/recapture/narrow-run.args) · [再読込の画面ログ](../../local/evidence/ui-fidelity/UIF-07-99/recapture/narrow-reopen-sheet.txt) · [検証結果](../../local/evidence/ui-fidelity/UIF-07-99/verification.json)
