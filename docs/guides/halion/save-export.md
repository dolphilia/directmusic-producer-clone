# 保存・移行・書き出し

## 編集を続けるために保存する

再生を停止して **ファイル → プロジェクトを保存** を選び、変更したSegmentも保存対象にします。Producerを閉じて別起動からProjectを開き、**Default** 行と第1小節、第3小節の音色を確認します。エディターでMixer、AUX、必要な公開オートメーションを確認し、同じ位置から再生します。

| 保存・移行するもの | 中身 |
| --- | --- |
| Projectの **.pro** | 標準音源、ラックの状態と配線、名前付きオートメーション、登録したSonic GM名、文書への参照 |
| Projectが参照するSegment等 | ノートとCC、BandのProgram参照、AudioPath、Waveなど曲の素材。外部参照はフォルダ構成ごと保持 |
| **Save Multi As…** で保存した **.vstpreset** | ラック全体を再利用するための控え。読み込んだ音色が必要とするサンプルは別途必要 |
| **Open Preset File…** で選んだ単体 **.vstpreset** | 元のファイルを保持。別のMacで場所が変わった場合はBandから選び直す |
| Steinberg側のVST3・ライセンス・コンテンツ | 両方の環境で必要な製品とライブラリを有効にする。Sonicの独自GM番号とRatingも確認 |

同じ **.vstpreset** 拡張子でラック全体と単体Programが保存されます。ファイルの用途を名前で区別しておくと、移行後の再選択が容易になります。[音色の選び方](sounds.md) · [ライブラリ移動と登録](https://helpcenter.steinberg.de/hc/en-us/articles/14319516236690-Moving-VST-Sound-Content)

## 全区間と範囲をWAVにする

1. 書き出すSegmentを選び、**ファイル → オーディオを書き出し…**（Export Audio…）を開きます。**Start (ticks)** を0、**End (exclusive ticks)** をSegmentの終端にします。例の4小節では12288です。**Choose File…** からWAVを保存します。
2. 同じSegmentで **Start (ticks)** を6144にすると、第3小節頭から書き出せます。別のファイルに保存し、曲頭から通したWAVの第3小節とProgram、音量、パン、Send、エフェクトの変化を比較します。
3. 途中範囲は、先行する演奏やコントローラーを再現するために処理時間がかかる場合があります。SonicのGM変更やAスロットの再利用がある曲は、切替を進めるために実時間に合わせて処理する場合があります。ゆらぎのある音色は、音高と発音位置、左右バランス、残響を照合します。[16パートと範囲WAVの比較](../../development/halion-integrated-release-2026-12-08.md)

HALionの出力は、Producerで処理したDLS、SoundFont、Waveの出力などとステレオミックスに合流します。HALion自体のInsertやAUX、Masterを調整すると、そのHALionの音に反映されます。ProducerのAudioPathでDLSやWaveを加工している混在曲では、HALionからのステレオ出力は別経路で合流します。[ライブの出力経路](../../../modules/engine/src/audio_player.cpp) · [WAVの出力経路](../../../apps/desktop/src/playback/AudioExport.cpp)

    Sequence・Band → 標準HALion → Slot Insert・AUX → HALionのステレオ出力 ┐
    DLS・SoundFont・Wave → Producerのミックス・AudioPath ─────────────┼→ ミックスWAV
    個別割り当ての別プラグイン → プラグインの出力 ────────────────────┘

## MIDIファイルで受け渡す

**ファイル → MIDIファイルを書き出し…**（Export MIDI File…）はノートやMIDIで表現できるProgram Change、CCを渡す用途に使います。相手の環境では音源とProgram番号の対応を確認します。HALionのMediaBay参照、Multi、エフェクト、CC102を公開パラメーターへ割り当てる設定はProducer Projectと音源側にあります。音の完成形を渡すときはWAVを使います。
