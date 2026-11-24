# music

音符、Clip、テンポ・拍子、音楽時刻、和声、Pattern、決定的な音符生成を所有する。JUCE、OS API、GUI、ファイルパスへ依存させない。

ターゲットは`producer_music`。現在は768 PPQの64bit時刻、音符、TempoMapとsample位置変換、64bit整数のMeterMap、signed snap、controller曲線の評価を実装している。

旧実装を参照する入口は[テンポ](../../legacy/windows/src/tempo/tempo_track.h)、[Timeline](../../legacy/windows/src/producer/timeline.h)、[Sequence](../../legacy/windows/src/producer/sequence.h)。これらを直接リンクせず、必要な型・規則から依存を除去して抽出する。
