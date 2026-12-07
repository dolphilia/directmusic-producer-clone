# HALion 7のパート別MIDIミキサー

2026-12-07。macOS 15.8.3 arm64 Release、JUCE 9.0.5、HALion 7 VST3 7.5.10.1206。既存のSequenceが送るMIDI CCで、標準音源の同じHALionインスタンスに割り当てた2パートを比較した。PChannel 1は曲頭のA1にGMピアノ、Band切替後のB2に `All Bars`。PChannel 16は同時に発音するA16のピアノを対照とした。[標準音源の計画](../plans/macos-halion-default-synthesizer-plan.md#5-ミキサーとエフェクトを操作する) · [HALionの工場MIDI割り当て](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html)

## WAVで確認した制御

同じ音符とBandを含む2本の48 kHzステレオWAVを、指定CCの有無だけを変えて書き出した。PChannel 1のC4と対照のA4の基音振幅を各区間で測った。数値は16 bit PCMのLSB換算。

| 操作 | PChannel 1の変化 | PChannel 16の対照 |
| --- | --- | --- |
| A1にCC7=0 | 左820→0.21、右1,154→0.31 | 左右の差は各0.18 LSB未満 |
| B2にCC10=0 | 左987、右0.075 | 左右の差は各0.18 LSB未満 |
| B2にCC10=127 | 左23、右1,389 | 左右の差は各2.6 LSB未満 |
| B2にCC11=0 | 左1,139→157、右957→83 | 左右の差は各0.18 LSB未満 |
| B2にCC11=127を再送 | 左1,232、右1,099 | 左右の差は各1.7 LSB未満 |

CC11の低下時にも残響を含む信号が残った。既存のMIDI配送で音量・パン・Expressionが両ポートに届いた。[既存のラックとMIDI配送](../../apps/desktop/src/playback/PluginRack.cpp)

Project、WAV、計測と再現スクリプト16点を保管し、SHA-256を照合した。[比較結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-mixer-2026-12-07.mrTNwSZc/cc-comparison.txt) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-mixer-2026-12-07.mrTNwSZc/SHA256SUMS)

## AUX SendとReverb Mix

HALionエディターのMixerで `AUX FX 1` にReverbを挿入し、A1とA2の各スロットに `Send → AUX FX 1` を置いた。A1とA2に同じピアノを割り当て、ReverbのMixを `Assign to New Automation` で公開した。アプリで利用できる名前は `Reverb.Mix`、VST3 IDは `303169537` だった。Luaの独立試験ではReverbとREVerence、および4つのAUXバスを取得できた。試したSendの型名からはノブを作成できなかったため、検証状態はエディターで設定した。[HALionのAUXとMIDI](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/midi_controllers_and_aux_fx_c.html) · [HALionのオートメーション設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/automation/automation_setting_up_c.html)

Plug-in Instrumentsで既定HALionを選び、`HALion Automation…` に `1/102=Reverb.Mix` と入力すると、PChannel 1のCC102をReverb Mixへ割り当てられる。割り当て用のCCは102〜119。曲中では同じSequenceのCCレーンを使い、プロジェクトにはPChannel、CC、VST3 ID、公開名を保存する。CC91〜94は各パートのAUX Sendに配送する。途中開始やループ復帰時には、演奏位置より前に設定したSendと割り当て済みCCをノートより先に復元する。[割り当て画面](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [MIDIの状態復元](../../modules/engine/src/renderer.cpp)

| 比較 | ReleaseのPCMで観測した結果 |
| --- | --- |
| PChannel 1のCC91を127または0 | 最初のノートの後0.60〜1.00秒の残響がRMS 379.55／0.96 LSB。対照のPChannel 2は最大1 LSB差 |
| 同一ProjectでCC7・CC10・CC11とCC91を使用し、2.75秒でCC102を0から127へ | 最初の残響はMix 0固定のWAVと一致。切替後3.60〜4.00秒の残響がRMS 287.71 LSBで、Mix 127固定のWAVと一致。対照のPChannel 2はMix 0固定と最大7 LSB差 |
| 演奏後にSave Projectし、別起動で全区間をWAVへ | 48 kHz・2ch・336,000フレーム。保存前後のWAVのSHA-256が一致 |
| 保存後に2.875秒から範囲WAVへ | 切替後の残響RMSは287.71 LSBで、全区間WAVの対応区間と一致 |
| 実機の公開名と異なる保存名を同じVST3 IDで指定 | 不一致を表示し、WAVの公開を中止。CTestでは公開名を変更し、同じIDを再利用した別パラメーターへ値を送らないことも照合 |

保存前の通常再生で48 kHzのCore Audio callbackに発音を確認し、Releaseの全CTest 161件が通過した。エフェクト操作の実機試験はReverb MixとAUX FX 1を対象とした。Quick ControlsとAUX FX 2〜4の個別PCM照合、物理出力の録音・聴取は未実施。試験Projectのオートメーション割り当ては設定と同じ保存形式を検証スクリプトで作成した。87件の検証資料を保管し、SHA-256を照合した。[PCMの比較値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-aux-2026-12-07.xRPNisCb/verified-automation.json) · [全資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-aux-2026-12-07.xRPNisCb/SHA256SUMS)
