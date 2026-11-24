# UIF-07-79 再展開したProjectを閉じる際の保存確認

## 原版と比較条件

O。図73（462×117 px）と本文を照合した。原版ではSfxAlarmをCtrl+Sで保存し、子窓を閉じて開き直すと折りたたまれていた。2行を再展開してProjectを閉じると、`The Segment 'SfxAlarm.sgp' has been modified. Save changes?` と表示された。左からYes、Yes All、No、No All、Cancelの順で、Yesに既定枠がある。原版で保存確認を出した時点の展開状態の格納形式は資料から特定できていない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[図73](../../legacy/windows/docs/analysis/original-gui/figures/param-73-close-farm-project.jpg) · [原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#2つのパラメーターと再読込) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-79/original.sha256)

D・L。UIF-07-77で保存した幅別Projectを複製した。macOS 15.6.1、Retina 2×のReleaseを幅別に起動し、ファイル選択画面でケース専用コピーのパスを照合した。Command+Sで子窓のSGPを保存し、子窓を閉じて開き直すと `Feedback,WetDryMix` の1行だった。修正前の別コピーでは、再展開してもSGPに未保存印が付かず、Projectを閉じると子窓の保存に伴うProject全体の確認が出た。[比較入力の来歴](ui-fidelity-uif-07-77-2026-11-17.md#保存別起動と判定) · [修正前の確認](../../local/evidence/ui-fidelity/UIF-07-79/wide-baseline-closed.txt) · [900 ptの子窓再読込](../../local/evidence/ui-fidelity/UIF-07-79/narrow-run-child-reopen.jpg)

## 修正と保存確認

I。Echoの開閉状態を、Parameter Controlの対象ごとのMac用設計チャンク `pcdv` で保持した。既存のSGPはこの記録がなければ折りたたみで開く。展開時に文書の未保存状態と履歴へ反映し、既存の文書単位の保存確認を通す。Parameter Controlの対象・曲線や再生用の改訂番号は保持する。既存の未知形式のチャンクは保持する。原版とのファイル互換性は未照合。[設計チャンク](../../modules/formats/src/param_control.cpp#L199) · [文書履歴](../../modules/project/src/document.cpp#L137) · [Timelineの開閉処理](../../apps/desktop/src/editors/Timeline.cpp#L6065)

L。両幅で再展開するとSfxAlarm.sgpに未保存印が付き、File > Close Project FarmGameProjectで原版と同じ文言、5ボタンの順序、Yesへの既定フォーカスを確認した。1280 ptでCancel、900 ptでEscを押すと、展開した2行と未保存印を保ってTimelineへ戻った。幅別コピー各21ファイルのハッシュと更新時刻が取消し前後で一致した。閉じ直して1280 ptはYes、900 ptはEnterで保存を確定した。Projectと子窓が閉じた。Macの確認画像はウィンドウ全体の縮小合成であり、本文・ボタン・フォーカスはアクセシビリティ出力でも照合した。原版との細かな字形・寸法の比較は保留。[1280 ptの確認](../../local/evidence/ui-fidelity/UIF-07-79/wide-run-prompt.txt) · [900 ptの確認画像](../../local/evidence/ui-fidelity/UIF-07-79/narrow-run-prompt.jpg) · [取消し後の2行](../../local/evidence/ui-fidelity/UIF-07-79/narrow-run-cancelled-detail.png) · [保存・閉鎖後](../../local/evidence/ui-fidelity/UIF-07-79/narrow-run-project-closed.txt)

## 保存値と判定

L・D。両幅のSGPはバイト一致した。差は `pcdv` の12バイト追加と親チャンクの長さ。空のFeedback、409〜1940 ticksのWetDryMix Linear、Wave、埋め込みAudioPathを保持した。PROではSfxAlarmのサイズと保存時刻を更新し、参照20件と他19ファイルを保持した。複製元42ファイルは内容・更新時刻が一致した。文書APIでUndo／Redo、再生用の改訂番号、保存データからの展開状態と未知形式の保持を照合した。修正して受入。Parameter Control資料の31/33図を目視した。Release CTest 145件成功。[RIFF・参照と取消しの検証](../../local/evidence/ui-fidelity/UIF-07-79/verification.json) · [文書APIの検証](../../local/evidence/ui-fidelity/UIF-07-79/narrow-document-verification.log) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-79/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-79/ctest-release.log)
