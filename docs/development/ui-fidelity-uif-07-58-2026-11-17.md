# UIF-07-58 開き直したAdd ParameterのTools選択

## 原版と比較入力

O。図34（396×218 px）を目視した。原版の本文では、ToolsのままCancelして空行に戻り、同じAdd Parameterを開き直した直後もToolsが選ばれている。図34ではStageは白地で `from toolgraph in this segment`、Object・PChannels・Parameterは空欄。Object・Parameter・OKは無効、StageとCancelは有効。原版の正確な初期フォーカスと、アプリ再起動や別文書での保持範囲は資料から特定できない。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図34](../../legacy/windows/docs/analysis/original-gui/figures/param-34-reopen-dialog.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-58/original.sha256)

D。UIF-07-57で取り消した幅別Projectを複製した。各プロセスで独立した設定を使い、Fileメニューから `FarmGameProject.pro` を開いた。SfxAlarmにはGroup 1のWaveと対象未設定のParameter Controlが各1件ある。原版の調査用コピーとの同一性は未確認。[前回の比較入力](ui-fidelity-uif-07-57-2026-11-17.md#原版と比較入力) · [今回のファイル選択](../../local/evidence/ui-fidelity/UIF-07-58/wide-file-selection.txt)

## 選択の保持とフォーカス

L・I。修正前のReleaseでToolsに切り替えてCancelすると、開き直したダイアログはDMOs、Segment側のAudioPath、Echo1、WetDryMixに戻った。修正後は同じアプリの起動中に、直前に表示したダイアログからTools／DMOsを引き継ぐ。Stageと対象欄は選んだ種別の初期値で組み立て、Toolsに対象がなくOKが無効な場合はToolsラジオに初期フォーカスを置く。これは白地のStageを維持しつつ、左右キーで種別を切り替えられるMac側の選択。種別の保持は一時的な画面状態として扱う。[修正前の再表示](../../local/evidence/ui-fidelity/UIF-07-58/before-reopened.txt) · [種別の引継ぎ](../../apps/desktop/src/Main.cpp#L4276) · [初期フォーカス](../../apps/desktop/src/editors/AddParameterDialog.h#L100)

L。1280 ptはマウスでToolsとCancelを選び、900 ptはShift＋Tabと右キーでToolsへ移り、Escで閉じた。いずれも同じSfxAlarmの空行から開き直し、Toolsの選択とフォーカス、白地のStage、3欄の空表示、無効なObject・Parameter・OKを確認した。900 ptでは開き直した直後のEnterで確定されず、左キーでDMOsに戻して取り消した場合は次回にEcho1、PChannels 11、WetDryMix、有効なOKが再表示された。タイトルバー、字形、枠、色、フォーカス枠の細部には差が残る。[1280 ptの再表示](../../local/evidence/ui-fidelity/UIF-07-58/wide-reopened.jpg) · [900 ptの再表示](../../local/evidence/ui-fidelity/UIF-07-58/narrow-reopened.jpg) · [Enter後](../../local/evidence/ui-fidelity/UIF-07-58/narrow-reopened-return.txt) · [DMOsへの復帰](../../local/evidence/ui-fidelity/UIF-07-58/narrow-dmos-reopened.txt)

## 判定

修正して受入。両幅で2度目のCancel／Esc後も同じ空行へ戻り、Option＋右で編集位置が `1:2:0` から `1:2:1` へ進んだ。比較入力21ファイルの内容と更新時刻は両幅で一致し、RIFFでGroup 1のWaveと空の `LIST:prmt` を確認した。ReleaseビルドとCTest 145件に成功。Parameter Control資料の10/33図を照合した。次は図36のEcho1のパラメーター候補を確認する。[取消し直後の空行](../../local/evidence/ui-fidelity/UIF-07-58/narrow-cancelled.jpg) · [検証結果](../../local/evidence/ui-fidelity/UIF-07-58/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-58/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-58/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
