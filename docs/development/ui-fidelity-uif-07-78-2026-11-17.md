# UIF-07-78 FeedbackとWetDryMixを一緒に展開・折りたたみ

## 原版と比較条件

O。図66（1280×752 px）には、同じGroup 1・PChannel 11・Echo1に属する高さ82 pxの2行がある。上のFeedbackは空で、下のWetDryMixには赤いLinearと黒い選択ハンドルが見える。両行の背景は灰色で、右上にマイナスが1個ずつある。本文ではFeedback側のマイナスを押すと `Feedback,WetDryMix` の1行へ戻る。図66の選択色を目視し、計画書の青という記述を修正した。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図66](../../legacy/windows/docs/analysis/original-gui/figures/param-66-expand-two.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#2つのパラメーターと再読込) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-78/original.sha256)

D・L。UIF-07-77でFeedbackを保存した幅別Projectを複製した。macOS 15.6.1、Retina 2×のReleaseを個別設定で起動し、ファイル選択画面で専用コピーのパスを照合した。停止中のSfxAlarmの子窓を最大化し、横ズームを5回押した。Macでは比較コピーを開いた直後に一度展開し、選択前の青い曲線も確認した。WetDryMixをクリックして赤い選択にし、Feedback側から折りたたんで再展開した。修正前は赤い選択を保持した状態でWetDryMixの背景が黄色だった。[比較入力の来歴](ui-fidelity-uif-07-77-2026-11-17.md#保存別起動と判定) · [修正前の再展開](../../local/evidence/ui-fidelity/UIF-07-78/wide-baseline-expanded-selection-detail.png) · [未選択で展開](../../local/evidence/ui-fidelity/UIF-07-78/wide-verified-expanded-clean-detail.png)

## 修正と照合結果

I・L。開閉ボタンから展開したときは値領域の背景を灰色で描き、選択曲線の赤とハンドルを保持するようにした。値領域の曲線を直接クリックしたときは従来の黄色の表示を確認した。両幅で展開後に空のFeedback、曲線のあるWetDryMixの順に並び、両行が82 pt。Retina画像で境界はy=496、660、824、右上にマイナスが1個ずつあった。図66と幅・字形に差があり、Macの時刻線は選択した曲線の開始、図66は曲線の内側にある。[背景の描画](../../apps/desktop/src/editors/Timeline.cpp#L3946) · [開閉処理](../../apps/desktop/src/editors/Timeline.cpp#L6070) · [1280 ptの再展開](../../local/evidence/ui-fidelity/UIF-07-78/wide-verified-expanded-detail.png) · [900 ptの再展開](../../local/evidence/ui-fidelity/UIF-07-78/narrow-verified-expanded-detail.png)

L。両幅でFeedbackのマイナスを押し、22 ptの `Feedback,WetDryMix` 1行に戻った。900 ptではWetDryMixのマイナスでも一行に戻った。再展開後のF11はWetDryMixを表示し、開始409、終了1940 ticks、端点 `24.691 → 58.025`、Linearを照合できた。折りたたみ後もTimelineがフォーカスを持ち、1280 ptではOption＋右で時刻線が409から410 ticksへ動いた。各操作でSfxAlarm.sgpに未保存印は付かなかった。[Feedback側から折りたたみ](../../local/evidence/ui-fidelity/UIF-07-78/wide-verified-folded-detail.png) · [WetDryMix側から折りたたみ](../../local/evidence/ui-fidelity/UIF-07-78/narrow-verified-folded-detail.png) · [再展開後のProperties](../../local/evidence/ui-fidelity/UIF-07-78/narrow-verified-curve-properties.jpg) · [折りたたみ後のキー操作](../../local/evidence/ui-fidelity/UIF-07-78/wide-verified-keyboard.txt)

L・D。保存操作をせず終了した。幅別コピー42ファイルと複製元42ファイルで内容・更新時刻の一致を確認し、空のFeedbackとWetDryMixの曲線、Projectの参照20件を照合した。修正して受入。Parameter Control資料の30/33図を目視した。Release CTest 145件成功。[画像・RIFF・ファイルの検証](../../local/evidence/ui-fidelity/UIF-07-78/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-78/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-78/ctest-release.log)
