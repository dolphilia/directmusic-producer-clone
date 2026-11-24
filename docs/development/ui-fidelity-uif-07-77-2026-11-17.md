# UIF-07-77 Echo1のFeedbackを追加した折りたたみ行

## 原版と比較条件

O。図65（1280×752 px）は同じ埋め込みAudioPathのEcho1にFeedbackを追加した後の画面。Group 1・PChannel 11のヘッダーは `1: 11: Echo1`。折りたたみ時は高さ22 pxの1行に `Feedback,WetDryMix` が表示され、右端に四角い展開ボタンがある。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。原版の保存調査はWetDryMixの曲線1本と空のFeedbackを確認している。原版RIFFの物理的な格納順は未照合。[図65](../../legacy/windows/docs/analysis/original-gui/figures/param-65-two-parameters.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#2つのパラメーターと再読込) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-77/original.sha256)

D・L。UIF-07-76で照合した幅別Projectを独立したケース用コピーにした。macOS 15.6.1、Retina 2×のReleaseを個別設定で起動し、ファイル選択画面で各パスを照合した。SfxAlarmの子窓を最大化して横ズームを5回押した。入力にはWave、埋め込みAudioPathと、409〜1940 ticksのWetDryMixのLinear曲線1本がある。修正前にFeedbackを追加すると、WetDryMixとFeedbackが別々の折りたたみ行に並び、展開ボタンが2つ出た。この操作は保存せず終了した。[比較入力](ui-fidelity-uif-07-76-2026-11-17.md#再選択と判定) · [修正前の2行](../../local/evidence/ui-fidelity/UIF-07-77/wide-baseline-added-detail.png)

## 修正と操作結果

I・L。同じParameter Controlの対象に属するEchoのパラメーターを、表示用の行でFeedback、WetDryMixの順に組み立てる。折りたたみ時は先頭行に名前を連結し、同じ対象に属する行の開閉を一緒に切り替える。追加でグループ内のパラメーター数が変わった側は折りたたんで表示する。各行は元のRIFF上のアドレスを使って編集する。[表示順の組み立て](../../apps/desktop/src/editors/Timeline.cpp#L2638) · [開閉処理](../../apps/desktop/src/editors/Timeline.cpp#L6068)

L。両幅で `Add New Parameter...` からDMOs、SegmentのAudioPath、`Echo1 / PChannel 11 / Feedback` を選んで確定した。1280 ptは展開済みのWetDryMix、900 ptは折りたたみ行から操作した。両幅で `1: 11: Echo1`、`Feedback,WetDryMix`、四角いボタン1個とTimelineのフォーカスを確認した。行の境界はRetina画像のy=496〜497とy=540〜541で、間隔は22 pt。原版とは横ズームと文字の字形に差がある。900 ptではFeedbackを選んでEscを押し、WetDryMixだけの表示と未保存印のない状態に戻ることも確認した。[追加ダイアログ](../../local/evidence/ui-fidelity/UIF-07-77/narrow-run-feedback.jpg) · [1280 ptの確定直後](../../local/evidence/ui-fidelity/UIF-07-77/wide-run-added-detail.png) · [900 ptの確定直後](../../local/evidence/ui-fidelity/UIF-07-77/narrow-run-added-detail.png) · [Escで取消し](../../local/evidence/ui-fidelity/UIF-07-77/narrow-cancelled-detail.png)

## 保存・別起動と判定

L・D。Save ProjectでSfxAlarm.sgpを保存し、両幅をそれぞれ別プロセスで開いた。折りたたみ行を復元し、展開してWetDryMixの `24.691 → 58.025`、時刻とLinearを確認した。ボタンでふたたび一行に戻った。SGPは両幅でバイト一致。既存の `prpl` の後ろに空のFeedback（インデックス1）のLISTを40バイト追加し、親チャンクの長さを更新した。RIFFの格納順はWetDryMix、Feedback。既存のWetDryMix曲線のバイト列、Group 1、Echo1の対象指定、Waveと埋め込みAudioPathを保持した。PROはSfxAlarmの更新時刻とサイズを更新し、参照20件を保持した。残る19ファイルと複製元42ファイルの内容・更新時刻を照合した。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-77/wide-reopen-summary-detail.png) · [900 ptの曲線Properties](../../local/evidence/ui-fidelity/UIF-07-77/narrow-reopen-curve-properties.jpg) · [900 ptの再折りたたみ](../../local/evidence/ui-fidelity/UIF-07-77/narrow-reopen-recollapsed-detail.png) · [RIFF・画面と参照の検証](../../local/evidence/ui-fidelity/UIF-07-77/verification.json)

L。別起動の再演奏は両幅で48 kHzのCore Audio callbackにWaveを70,235フレーム生成し、欠落0件で約1.463秒で自然終了した。Echoの自動化は現行再生で未対応と通知された。修正して受入。Parameter Control資料の29/33図を目視した。Release CTest 145件成功。[再生中の通知](../../local/evidence/ui-fidelity/UIF-07-77/narrow-reopen-play.txt) · [Core Audio callback](../../local/evidence/ui-fidelity/UIF-07-77/narrow-reopen-monitor.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-77/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-77/ctest-release.log)
