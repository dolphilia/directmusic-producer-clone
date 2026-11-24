# UIF-05-62 SfxCowのWave Track Properties

## 原版の観測

O。Wave項目を選択した状態からヘッダーへ移ると、同じ位置でWave Track Propertiesに切り替わる。上段はTrack Group Assignment、Flags、Wave Track、Wave Partの順。Wave Partの初期表示はWave、PChannel 12／SFX、Attenuation 0.0 dB、in random order、Lock ID <None>。Wave Trackは0.0 dBで、Lock variations to pattern trackとReset variation order on playはオフ。FlagsはEnable PlayとUse Clocktimeがオン。Track Group Assignmentはグループ1の単一選択。4枚を目視し、操作順は調査本文で確認した。[Wave Part](../../legacy/windows/docs/analysis/original-gui/figures/wave-15-cow-header.jpg) · [Wave Track](../../legacy/windows/docs/analysis/original-gui/figures/wave-16-cow-track-tab.jpg) · [Flags](../../legacy/windows/docs/analysis/original-gui/figures/wave-17-cow-flags-tab.jpg) · [Track Group Assignment](../../legacy/windows/docs/analysis/original-gui/figures/wave-18-cow-group-tab.jpg) · [原版の操作順](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#項目と-part-のプロパティ)

D。配布版SfxCow.sgpでは `trkh` のグループマスクが1、`trkx` が0x50、`wath` が音量0とフラグ0x02、`waph` がPChannel 11、モード1、Lock ID 0。PROの `pjpn` には0起点の11番にSFXが入っていた。Part名のWaveは `wplu/UNAM` にある。画面の12は1起点表示、Reset variation order on playは保持ビットの逆を表示する。[入力の独立検査](../../local/evidence/ui-fidelity/UIF-05-62/verification.json)

## macOS Release版の変更と照合

L。修正前はヘッダーでF11を押すとSegment Propertiesになった。F11と波形面のPropertiesからWave用の浮動ウィンドウを開き、波形とヘッダーの選択が変わると同じウィンドウの内容とタイトルを切り替えるようにした。Track側に原版の4タブを追加。ProjectのPChannel名は既存のMac設定に名前がなければPROから取得し、Timelineにも反映する。Part名・PChannel・音量、再生順とLock ID、Track音量とVariation、グループには既存の文書履歴を使う。[修正前の表示](../../local/evidence/ui-fidelity/UIF-05-62/before-header.jpg) · [浮動ウィンドウの切替](../../apps/desktop/src/Main.cpp#L3954) · [4タブの実装](../../apps/desktop/src/editors/WaveEditor.cpp#L1737) · [PChannel名](../../modules/formats/src/project.cpp#L81)

L。1280／900 ptでSfxCowの波形からF11で開き、F11を押し直さずにヘッダーへ移してWave Track Propertiesを確認した。4タブの初期値は原版に一致し、同じ画面位置から波形に戻るとSfxCowのWave Propertiesへ復帰した。900 ptではPChannelを13に進め、TimelineのEditからUndoし、シートを開き直して12／SFXを確認した。検証中に見つかったUndo後の古い表示は、再表示時に文書を再読込するよう修正した。両幅で入力21ファイルは全バイト一致。Release CTest 145件成功。[1280 ptのPart](../../local/evidence/ui-fidelity/UIF-05-62/main-part.jpg) · [900 ptのTrack](../../local/evidence/ui-fidelity/UIF-05-62/narrow-track.jpg) · [900 ptのFlags](../../local/evidence/ui-fidelity/UIF-05-62/narrow-flags.jpg) · [900 ptのGroup](../../local/evidence/ui-fidelity/UIF-05-62/narrow-group.jpg) · [Undo後のPart](../../local/evidence/ui-fidelity/UIF-05-62/narrow-part-undo.jpg) · [検証結果](../../local/evidence/ui-fidelity/UIF-05-62/verification.json) · [CTest](../../local/evidence/ui-fidelity/UIF-05-62/ctest-release.log)

表示と選択切替を修正して受入。Flagsは保存済みのEnable PlayとUse Clocktimeなどを灰色で表示する。編集は保留し、Waveの再生可否、時刻方式を切り替えたときの既存項目の変換、ControlとTransitionの挙動を照合する必要がある。原版画像下側のTransition欄はMacのFlagsに未実装。MacのシートはWave項目との切替で同じ高さを使うためタイトル込み274 ptあり、減衰の数値欄には原版の上下スピンがない。今回の試験は表示と編集履歴を対象とし、音声の確認は行っていない。
