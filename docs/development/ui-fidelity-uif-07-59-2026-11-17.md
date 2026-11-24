# UIF-07-59 Echo1のParameter一覧

## 原版と比較入力

O。図36（396×218 px）を目視した。DMOs、Segment側のAudioPath、Echo1、PChannels 11の状態で、Parameter欄の白地に `WetDryMix` が残る。一覧は欄の幅にそろって直下に開き、約13 pxずつの `WetDryMix` と `Feedback` が並ぶ。先頭行は青地に白文字で、灰色の外枠と白地の2行目がOK・Cancelの上部に重なる。原版のキー操作と取り消した直後のフォーカスは未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図36](../../legacy/windows/docs/analysis/original-gui/figures/param-36-echo-options.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-59/original.sha256)

D。UIF-07-58で取り消したProjectを幅別に複製し、独立した設定のReleaseでFileメニューから開いた。SfxAlarmにはGroup 1のWaveと対象未設定のParameter Controlが各1件ある。原版の調査用コピーとの同一性は未確認。[比較入力の来歴](ui-fidelity-uif-07-58-2026-11-17.md#原版と比較入力) · [今回のファイル選択](../../local/evidence/ui-fidelity/UIF-07-59/wide-file-selection.txt)

## 一覧の配置と選択

L・I。修正前は11 ptの一覧がParameter欄より上のPChannels欄に重なり、Parameter欄にも青い選択が描かれていた。Parameter欄に既存のリスト部品を使い、収まる場合は一覧をダイアログ内に表示する。両幅のRetina画像で欄と同じ幅554 px、欄の直下、枠を除いて26 pxずつの2行を確認した。欄を白地にし、先頭行にだけ青い初期選択を表示した。タイトルバー、字形、枠と色の細部は近似。ダイアログやディスプレイの端で一覧が収まらない場合は未照合。[修正前の一覧](../../local/evidence/ui-fidelity/UIF-07-59/before-popup.jpg) · [一覧の配置](../../apps/desktop/src/appearance/ProducerLook.cpp#L288) · [Parameter欄](../../apps/desktop/src/editors/AddParameterDialog.h#L63) · [1280 ptの一覧](../../local/evidence/ui-fidelity/UIF-07-59/wide-popup.jpg) · [900 ptの一覧](../../local/evidence/ui-fidelity/UIF-07-59/narrow-popup.jpg)

L。1280 ptでは矢印をクリックして開き、一覧外のクリックで閉じた。900 ptではShift＋TabでParameterに移り、F4で開き、下キーで `Feedback` を青くしてからEscで閉じた。両幅とも一覧の取消しでParameter欄にフォーカスが戻り、選択値は `WetDryMix`、OKは有効。その後、マウスとEnterで `Feedback` を選ぶ操作も確認した。選択後のCancel／Escで空行に戻り、Option＋右で編集位置が `1:2:0` から `1:2:1` へ進んだ。[下キーで移動した選択](../../local/evidence/ui-fidelity/UIF-07-59/narrow-highlight-second.jpg) · [一覧のEsc後](../../local/evidence/ui-fidelity/UIF-07-59/narrow-list-dismissed.txt) · [EnterでFeedbackを選択](../../local/evidence/ui-fidelity/UIF-07-59/narrow-feedback-selected.txt) · [Timelineへの復帰](../../local/evidence/ui-fidelity/UIF-07-59/narrow-focus.txt)

## 判定

修正して受入。両幅で入力21ファイルの内容・更新時刻を保持し、RIFFでGroup 1のWaveと空の `LIST:prmt` を確認した。ReleaseビルドとCTest 145件に成功。Parameter Control資料の11/33図を照合した。次は図38の `WetDryMix` を追加した直後の表示を照合する。[検証結果](../../local/evidence/ui-fidelity/UIF-07-59/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-59/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-59/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
