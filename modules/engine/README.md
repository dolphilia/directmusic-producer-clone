# engine

再生プラン、Transport、音声レンダリング、デバイスとMIDI入出力を所有する。`music`とJUCEの音声系に依存し、編集画面やプロジェクト保存処理には依存しない。

ターゲットは`producer_engine`。現在はsample位置で順序付けた再生プラン、64voiceの合成音／PCMサンプラー、Stop／Panic、CC7／10／11／64・pitch bendとJUCEのCore Audio adapterを実装している。primaryとは独立した再生session、loop・境界Stop、seek chase、速度、metronome／count-inを実装した。プランを非実時間側で作り、block境界で採用し、古いプランも非実時間側で破棄する。render内にvectorの生成・破棄やmutexを入れない。Core MIDIは固定queueのinput／captureと別workerのoutput、live monitor、take、Port・機器世代を接続した。Secondaryは独立した4つのRendererを固定バッファで合成する。TransitionはPrimaryのRendererで境界sampleを判定する。予約・現在の両方のプランの寿命を管理する。仕様と近似は[SecondaryとTransitionの記録](../../docs/development/reconstruction-r3-secondary-transition-2026-11-11.md)。DSPは後続で扱う。[Core MIDI記録](../../docs/development/reconstruction-r3-core-midi-2026-11-11.md)に計測範囲と残作業を記す。

旧[Conductor](../../legacy/windows/src/producer/conductor.cpp)は再生・停止等の規則を読む参照元。WindowsのCOM実装をそのまま新しいバックエンドとして使わない。

DLS向けにPChannel／bank／programと時刻区間によるsample選択、共有PCM、Region layer、key group、静的ADSRを追加した。試聴は別Rendererを固定bufferで混ぜる。PCM read frameのcounterをCore Audio検証にも出す。[DLS記録](../../docs/development/reconstruction-r4-dls-2026-11-11.md)に近似範囲を記す。

Wave clipは同じ64-voice score poolとcheckpointでsource phaseを復元し、mono／stereo PCMを共有する。clock／music-time位置と100 ns source offsetを区別する。MIDI Note Onへ変換せず、pitchはcent指定、左右別PCMとPChannel mixを使う。DLS／Wave／全PCMのread framesは別counter。検査とmixの近似は[Wave記録](../../docs/development/reconstruction-r4-wave-2026-11-11.md)を参照。
