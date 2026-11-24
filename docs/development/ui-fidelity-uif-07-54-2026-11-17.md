# UIF-07-54 Add Parameterの初期表示

## 原版と比較入力

O。図27（396×218 px）を目視した。上部に `DMOs` と `Tools` のラジオ、中央に `Stage`、`Object`、読み取り専用の `PChannels`、`Parameter`、下部右寄りに `OK` と `Cancel` がある。初期表示はDMOs、`from the Segment's audiopath`、`Echo1`、`11`、`WetDryMix`。OKは有効。図は窓の切り出しで、デスクトップ上の位置は未観測。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図27](../../legacy/windows/docs/analysis/original-gui/figures/param-27-add-parameter.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-54/original.sha256)

D。UIF-07-53の配布版Projectを複製した。SfxAlarmの埋め込みAudioPathは、0起点のPChannel 10を `Echo1` を持つBufferに割り当てる。入力のParameter Control TrackはGroup 1で対象未設定。原版の調査用コピーとの同一性は未確認。[比較入力の来歴](ui-fidelity-uif-07-53-2026-11-17.md#原版と比較入力) · [配布版と保存値の検証](../../local/evidence/ui-fidelity/UIF-07-54/verification.json)

## 初期表示と取消し

I・L。修正前はToolsと `New Velocity Tool` が初期選択で、DMOsに切り替えるとGUIDを含む名称が出てOKは無効だった。既存のラジオ、コンボボックス、読み取り専用欄とボタンを使って396×218 ptの窓を組み、DMOsとSegment側のStageを初期選択にした。AudioPathの保存されたエフェクト名とルーティングからEcho1と11を表示し、WetDryMixを選べる状態にした。[修正前の初期値](../../local/evidence/ui-fidelity/UIF-07-54/before-dialog.txt) · [修正前のDMOs](../../local/evidence/ui-fidelity/UIF-07-54/before-dmos.txt) · [ダイアログの配置](../../apps/desktop/src/editors/AddParameterDialog.h#L11) · [候補の読込](../../apps/desktop/src/Main.cpp#L4194)

L。1280／900 ptで空行の `Add New Parameter...` から開き、図27の初期項目、黒文字の11と有効なOKを確認した。1280 ptはCancel、900 ptはEscで閉じると空行に戻った。直後のOption＋右で編集位置は `1:2:0` から `1:2:1` に進んだ。両幅の21ファイルは内容と更新時刻が一致し、`LIST:prmt` は空のままだった。[1280 ptの初期表示](../../local/evidence/ui-fidelity/UIF-07-54/wide-initial.jpg) · [900 ptの初期表示](../../local/evidence/ui-fidelity/UIF-07-54/narrow-initial.jpg) · [900 ptのEsc後](../../local/evidence/ui-fidelity/UIF-07-54/narrow-cancelled.jpg) · [保存値と画面の検証](../../local/evidence/ui-fidelity/UIF-07-54/verification.json)

## OKの保存経路と判定

I・L・D。Route上のBuffer位置と、同じクラスの中でのEffectの位置を使ってEchoの対象を記録する。`WetDryMix` は0、`Feedback` は1とし、原版本文の候補順と `DSFXEcho` のメンバー順から採用した。原版の生 `prph` との同一性は未確認。独立したコピーで初期値のままOKを押して保存し、`proh` に0起点のPChannel 10、Stage `0x6100`、Buffer 0、クラス内の位置0と、埋め込みのEcho1と同じクラスGUIDを確認した。`prph` はParameter 0で曲線は0件。Wave Track、埋め込みAudioPathと他19ファイルを保持した。この段階の追加は対象の保存までで、Echoの発音は未対応。[DirectMusic SDKの対象指定](https://library.thedatadungeon.com/directx-2006-10/directmusic/htm/idirectmusicaudiopath8getobjectinpath.content.htm) · [DirectSound SDKのDSFXEcho](https://github.com/milliet/DDReader/blob/master/c/sdk-directx9/Include/dsound.h#L1285) · [対象の保存処理](../../modules/formats/src/param_control.cpp#L171) · [保存結果](../../local/evidence/ui-fidelity/UIF-07-54/verification.json)

修正して受入。タイトルバー、字形、枠とフォーカス表示には差が残る。Releaseをビルドし、CTest 145件が成功した。Parameter Control資料の6/33図を照合し、次は図28のDMO Stageの候補を確認する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-54/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-54/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
