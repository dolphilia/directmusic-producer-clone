# UIF-07-56 Performance側のWavesReverb

## 原版と比較入力

O。図29（396×218 px）を目視した。DMOsの `from the Performance's active audiopath` が青く選択され、Objectは `WavesReverb`、PChannelsは空欄、Parameterは `InGain` で、OKは有効。図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。撮影時のTransport側の経路名・保存値は資料から特定できず、原版のマウス／キー操作の詳細も未観測。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-parameter-control.md#空のトラックと-add-parameter) · [図29](../../legacy/windows/docs/analysis/original-gui/figures/param-29-performance-stage.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-56/original.sha256)

D。UIF-07-55の幅別比較入力を複製した。SfxAlarmにはGroup 1のWaveと対象未設定のParameter Controlが各1件あり、埋め込みAudioPathに `Echo1` がある。4プロセスで各コピーをFileメニューから開いた。1280 ptのTransport OptionsでPerformanceの既定経路が `Standard Stereo & Reverb` であることを確認した。原版の調査用コピーとの同一性は未確認。[比較入力の来歴](ui-fidelity-uif-07-55-2026-11-17.md#原版と比較入力) · [Transport Options](../../local/evidence/ui-fidelity/UIF-07-56/wide-transport-options.txt)

## Performance経路と対象の接続

L・I。修正前はSfxAlarmのAudioPathがあるとPerformance側のDMOを列挙せず、Performance側へ切り替えるとObjectとParameterは空欄でOKが無効だった。Segment側のDMOとPerformanceが実際に選んでいる経路のDMOをそれぞれ調べるようにした。演奏中のPerformance側には再生開始時の経路を使う。[修正前の画面](../../local/evidence/ui-fidelity/UIF-07-56/before-performance.jpg) · [ダイアログへの接続](../../apps/desktop/src/Main.cpp#L4194)

F・I。DirectX SDKの標準Stereo＋Reverbでは、Performanceの既定経路から全PChannel指定でバッファ1のWaves Reverb DMOを引ける。Mac版の標準経路のウェット側をEnvironmental Reverbから定義済みReverbバッファに変更した。Mac DSPでは従来の −18 dB Sendを使う。標準経路の確認ではステレオのドライ側、Send先のバッファ1、Wavesのクラスを照合した。Send接続を外した経路、Environmental Reverb、Standard Mono、Standard 3D (Dry) ではこのWaves対象が現れないことを確認した。[DirectX SDKの標準Stereo＋Reverb](https://documentation.help/DirectMusic/dmusapathsharedstereoplusreverb.htm) · [Mac版の経路定義](../../modules/formats/src/audio_path.cpp#L179) · [経路の検証値](../../local/evidence/ui-fidelity/UIF-07-56/preset.json)

## 両幅の表示・取消しと保存

L。1280 ptはマウス、900 ptはShift＋Tab、F4、上下キー、Enterで切り替えた。両幅でダイアログは396×218 pt。Performance側を選ぶとStageに青いフォーカスがあり、`WavesReverb`、PChannels空欄、`InGain`、OK有効を確認した。Segment側に戻すと `Echo1`、`11`、`WetDryMix`、OK有効に戻った。タイトルバー、字形、枠、選択色とフォーカス枠の細部には差が残る。[1280 ptのPerformance側](../../local/evidence/ui-fidelity/UIF-07-56/wide-performance.jpg) · [900 ptのPerformance側](../../local/evidence/ui-fidelity/UIF-07-56/narrow-performance.jpg) · [900 ptのSegment側への復帰](../../local/evidence/ui-fidelity/UIF-07-56/narrow-returned.txt)

L。Cancel／Escで空のParameter Control行に戻り、Option＋右で編集位置が `1:2:0` から `1:2:1` に進んだ。両幅とも比較入力21ファイルの内容・更新時刻を保持し、Group 1のWaveと空の `LIST:prmt` をRIFFで確認した。[1280 ptの取消し直後](../../local/evidence/ui-fidelity/UIF-07-56/wide-cancelled.jpg) · [900 ptの取消し後のキー操作](../../local/evidence/ui-fidelity/UIF-07-56/narrow-focus.txt) · [検証結果](../../local/evidence/ui-fidelity/UIF-07-56/verification.json)

I・L。別コピーでPerformance側を確定し、FileからSave Projectを実行した。WavesのクラスGUID `87fc0268-9a55-4360-95aa-004a1d9de26c`、全PChannel `0xfffffffb`、`DMUS_PATH_BUFFER_DMO` `0x6100`、バッファ1、インスタンス0、パラメーター0、曲線0件を保存済みRIFFから読み取った。既存Wave Trackと埋め込みAudioPathはバイト一致。対象番号はSDKの標準経路とパラメーター順に基づく実装上の選択で、原版の図29の操作から生成されたRIFF値との一致は未確認。確定の対応範囲は標準経路の `InGain`。一般のDMO編集、`InGain` 曲線の演奏、残響音の原版照合は残る。[オブジェクトヘッダーのSDK仕様](https://documentation.help/DirectMusic/dmusioparamcontroltrackobjectheader.htm) · [Waves ReverbのSDKパラメーター](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ee416840(v=vs.85)) · [RIFFへの追加](../../modules/formats/src/param_control.cpp#L184) · [保存時の確認](../../local/evidence/ui-fidelity/UIF-07-56/commit-check-save-prompt.txt) · [RIFF検証結果](../../local/evidence/ui-fidelity/UIF-07-56/verification.json)

## 判定

修正して受入。Parameter Control資料の8/33図を照合した。Releaseをビルドし、CTest 145件が成功した。次はTools側の対象が空の状態を確認する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-56/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-56/ctest-release.log) · [計画](../plans/macos-original-gui-refinement-plan.md#uif-07-拡張トラックとエディターの個別ケース)
