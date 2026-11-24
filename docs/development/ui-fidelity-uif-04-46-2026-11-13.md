# UIF-04-46 AudioPathのFileOutput挿入

| 来歴・画像ID | 目視した状態 |
| --- | --- |
| O・`out-70-effect-types.jpg`（301×86 px） | 挿入ダイアログの候補一覧。AEC、Chorus、Compressor、Distortion、Echo、FileOutput、Flangerの順で7行が見え、各行は「種類 : 種類」の形式。AECが選択表示。 |
| O・`out-74-transport-options-visible.jpg`（1280×752 px） | PChannel 12のStereo (L+R)・User DefinedのEffects Listに選択されたFileOutput1。PChannel 11にはChorus1、Echo1、Sendがこの順で並ぶ。右側のEffect PaletteはAECから始まり、Transport Optionsの経路はStandard Stereo & Reverb。 |
| D・`audiopath-help-04-insert-effect.gif` | Insert New Effectの上段にBase on existing effect、下段にInstance name。左にOK、右にCancel。 |

原版の実機ではAPFarm1.aupのPChannel 12の空欄を右クリックして挿入した。別の原版実機記録でも、挿入ダイアログの初期値はAEC : AECで、確定直後の効果が選択表示になる。[UI13の原版2枚](../../local/evidence/ui-fidelity/UIF-04-46/originals.jpg) · [実機の挿入手順](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-export-live.md#wave-の出力経路と警告) · [UI08の挿入と候補](../../legacy/windows/docs/analysis/original-gui/ui-08-audiopath-editing.md#apfarm1-の作成とエフェクトの順序)

L。macOS 15.6.1、Retina 2×のReleaseで、1280×828 ptと900×828 ptの作業コピーを使った。UIF-04-45のPChannel 12で鳴る合成WaveとSegmentに、独立したFileOutput Study.aupを追加した。PChannel 12は空のユーザー定義ステレオバッファー。隣のPChannel 11には既存効果の順序を確認できるよう、Macで利用できるWavesReverb1とMix-inへのSendを置いた。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-46/fixture.cpp) · [変更前のDesigner](../../local/evidence/ui-fidelity/UIF-04-46/before-designer.jpg)

Insert New Effectを、左下のOKと右下のCancelを持つ幅282 ptのダイアログに変更した。変更前はWavesReverbが初期値で、候補は効果名だけ、確定ボタンはApplyだった。変更後はAEC : AECから始まる7行の一覧を使い、FileOutput : FileOutputを選ぶとFileOutput1が入る。Effect Paletteも原版画像の順に揃え、単一PChannelの表示を `12–12` から `12` にした。Macで挿入できる候補はFileOutputとWavesReverbで、それ以外は灰色に表示する。Chorusをクリックしても一覧が開いたままで、AECの初期状態ではOKが無効になることを確認した。候補一覧はMacで255×86 pt、原版の切り抜きは301×86 px。タイトルバー、文字、スクロールバー、Designerの行高と列幅には差が残る。[原版の候補と保存後](../../local/evidence/ui-fidelity/UIF-04-46/originals.jpg) · [Macの候補](../../local/evidence/ui-fidelity/UIF-04-46/main-choices.jpg) · [FileOutput選択直後](../../local/evidence/ui-fidelity/UIF-04-46/main-draft.jpg)

両幅でPChannel 12の空欄を右クリックし、Insert Effectを開いた。通常幅ではFileOutputを選んでCancelを押し、保存後のAUPが編集前とバイト単位で一致することを確認した。次にOKで挿入し、Undoで消え、Redoで同じ行に戻った。900 ptではEscによる取消しと、名前欄へTabで移動してEnterで確定する操作を確認した。挿入直後は対象行のFileOutput1が選択され、別プロセスでProjectを開き直してもPChannel 12に1件だけ復元された。両幅で保存したRIFFは、元のAudioPathの対象バッファー先頭にFileOutput1だけを挿入した結果とバイト単位で一致した。隣の効果の順序、ステレオバス、SegmentとWaveの保存内容も照合した。[両幅と別起動の表](../../local/evidence/ui-fidelity/UIF-04-46/macos-designer.jpg) · [アクセシビリティ記録](../../local/evidence/ui-fidelity/UIF-04-46/ax.json) · [RIFF照合](../../local/evidence/ui-fidelity/UIF-04-46/verification.txt)

Release CTestは145件成功。UIF-04-46を修正して受入。Designerの右ペイン、下部の操作ボタン、狭幅で隣接するSendの長いラベルが切れる点は残差。Transport OptionsのAudioPath切替と収録経路は次のケースで照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-04-46/ctest-release.log)
