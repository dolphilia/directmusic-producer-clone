# UIF-07-57 Tools側に対象がないAdd Parameter

## 原版と比較入力

O。図30（396×218 px）を目視した。上段のToolsが選ばれ、Stageは白地で `from toolgraph in this segment`。ObjectとParameterは灰色の矢印付きの空欄、PChannelsは読み取り欄が空で、OKは灰色、Cancelは有効。原版の本文にも同じ状態とCancel後に空行へ戻った記録がある。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。原版でのキー操作とポインターに隠れたフォーカス枠は未確認。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図30](../../legacy/windows/docs/analysis/original-gui/figures/param-30-tools-no-target.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-57/original.sha256)

D。UIF-07-56で取り消したProjectを幅別に複製し、それぞれ独立した設定とプロセスでFileメニューから開いた。SfxAlarmのGroup 1にWaveと対象未設定のParameter Controlが各1件ある。照合したRelease実行ファイルはUIF-07-56とSHA-256が一致する。原版の調査用コピーとの同一性は未確認。[前回の比較入力](ui-fidelity-uif-07-56-2026-11-17.md#原版と比較入力) · [今回のファイル選択](../../local/evidence/ui-fidelity/UIF-07-57/wide-file-selection.txt) · [実行ファイルと入力の照合](../../local/evidence/ui-fidelity/UIF-07-57/verification.json)

## 表示と操作

L。1280 pt・900 ptともSfxAlarmの空行からAdd Parameterを開いた。初期状態のDMOs、Echo1、PChannels 11、WetDryMixを確認したあと、1280 ptではToolsをクリックし、900 ptではShift＋TabでDMOsへ移って右キーでToolsを選んだ。両幅でToolsにフォーカスがあり、Stageは `from toolgraph in this segment`、Object・PChannels・Parameterは空欄。Object・Parameter・OKは無効、StageとCancelは有効だった。[1280 ptの画像](../../local/evidence/ui-fidelity/UIF-07-57/wide-tools.jpg) · [900 ptの画像](../../local/evidence/ui-fidelity/UIF-07-57/narrow-tools.jpg) · [900 ptのフォーカスと項目状態](../../local/evidence/ui-fidelity/UIF-07-57/narrow-tools.txt)

O・L。Mac版は396×218 pt。上段の2つのラジオボタン、縦4欄、右下のOKとCancelの並びを照合した。Stageの白地と空欄の灰色を同じ位置で採色し、図30の灰色RGB 240に対し両幅で236〜238だった。ネイティブのタイトルバー、字形、矢印・枠・フォーカス表示の細部は近似。[採色の検証値](../../local/evidence/ui-fidelity/UIF-07-57/verification.json)

L。1280 ptでObjectとParameterの矢印、OKを順にクリックしても一覧や確定は起きなかった。900 ptではToolsにフォーカスがある状態でEnterを押してもダイアログに留まり、TabはStageから無効欄を飛ばしてCancelへ移動した。Cancel／Escで同じ空行に戻り、Option＋右で編集位置が `1:2:0` から `1:2:1` へ進んだ。[無効欄のクリック後](../../local/evidence/ui-fidelity/UIF-07-57/wide-disabled-clicks.txt) · [Enter後](../../local/evidence/ui-fidelity/UIF-07-57/narrow-return.txt) · [Tabで移ったCancel](../../local/evidence/ui-fidelity/UIF-07-57/narrow-cancel-focus.txt) · [Timelineへの復帰](../../local/evidence/ui-fidelity/UIF-07-57/narrow-focus.txt)

## 判定

現行実装で受入。両幅で21ファイルの内容と更新時刻が取消し前の入力に一致し、RIFFでGroup 1のWaveと空の `LIST:prmt` を確認した。Release CTest 145件が成功した。Parameter Control資料の9/33図を照合した。Tools選択の再表示は図34のケースで照合する。[独立検証結果](../../local/evidence/ui-fidelity/UIF-07-57/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-57/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
