# Sonic 7の全Slot使用時に休符で行うGM音色切替

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion Sonic 7 VST3 7.5.10.1206。保存済みMultiでは、実際のSlotがオルガンでもProgram ChangeパラメーターがGMピアノの値を返すことがある。同じ値の送信で切り替わらないため、対象チャンネルの休符に、別の値を経由してピアノの値を再送する処理を接続した。[以前の同一Slotでの測定](halion-expansion-sonic-band-switch-2026-12-08.md#空きがない場合) · [開始時の再送処理](halion-expansion-sonic-mid-start-2026-12-08.md)

## 切替の条件

- 空きSlotに対象のGM音色を準備できる場合は、既存の空きSlotを使う。全Slotが使用中の場合や追加出力のため元のSlotを使う場合は、Bandの切替から同じPChannelの次のNote Onまでの区間を調べる。GMドラムのch 10、単体Program、バンク付きのProgram Change、Slot固有のオートメーションは対象外とした。
- SequenceのノートとMIDIイベントから休符を算出できるSegmentが対象。テンポを継承するSegmentや、Pattern／Style、Script、他のSegment起動、Mute Trackの再割当を含むSegmentは、従来と同じタイミングでGMを切り替える。折り返しをまたぐ休符は使わない。
- 再生中は対象Slotだけを監視する。鍵盤とCC64を解除し、解除を処理した後に50 ms経過した時点で、実際の再生速度で次のノートまで5.5秒以上あれば準備を始める。必要時に別の値を500 ms処理させてから、希望の値を送り、5秒の準備時間を取る。停止や再生位置の巻き戻りで残った再送は取り消す。途中開始の音色は従来の開始準備で復元する。
- 約6秒の余裕を案内する。短い休符では従来のGM切替を使い、保存時のMultiによっては旧音色が残る。

[休符の計算](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [MIDI配送と再送](../../apps/desktop/src/playback/PluginRack.cpp)

## 実機での音声照合

16パートを使用し、PChannel 16にオルガンを保存したMultiから再生した。1.5秒でC3を鳴らし、2秒でピアノのBandへ切り替え、2.167秒で鍵盤、2.700秒でペダルを離した。次のE♭4は10秒、GMドラムは11秒に配置した。採取は48 kHz。表は左チャンネルの対象周波数成分にHann窓をかけた大きさで、切替前の保持音と切替後の初音を区別するために使った。

| 条件 | ペダル下のC3（2.22〜2.36秒） | 休符後のE♭4（10.03〜10.14秒） |
| --- | ---: | ---: |
| 修正前の全区間WAV | 80.76 | 27.39 |
| 修正後の全区間WAV | 63.97 | 430.30 |
| 修正後の範囲WAV（tick 13,824〜17,920） | — | 430.30 |
| 修正後のCore Audio callback | 73.07 | 427.45 |
| 12秒のループを1回折り返したCore Audio callback | 76.09 | 427.45 |

修正後はペダルを離した後にC3が消え、最初のE♭4はピアノ単独のWAV対照と一致した。GMドラムの区間は、修正前後の全区間WAVの左チャンネルで最大差1 LSBだった。同じMultiでペダル解除から約5.3秒後にE♭4を置いた短い休符の試験では、修正後もオルガンのままだった。

切替後に検証Projectを保存し、元のProjectとVST3コンポーネント状態をバイト単位で比較した。保存済みMultiのコンポーネント状態は一致した。[保存前後のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-occupied-rest.s6ZDTfq5/saved-state/component.json)

ReleaseのCTestは163件通過した。ラックの回帰試験で、鍵盤・ペダルの保持中は切り替えを始めず、解除後に再送すること、2倍速で準備時間が不足するときは通常のGM切替に戻ることを確認した。[測定結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-occupied-rest.s6ZDTfq5/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-occupied-rest.s6ZDTfq5/ctest.log)

## 最新ReleaseでのMuteとSolo

同じ16パートのProjectを3回起動し、操作なしの対照と、演奏中にHALionミキサーを操作した収録を比較した。いずれも1.5秒のオルガンが鳴った。約1.84秒にPChannel 16をMuteすると鍵盤とペダルで保持したオルガンが止まった。3.30秒にMuteを解除すると、休符後のピアノとPChannel 10のドラムは対照と同じ区間レベルに戻った。別起動で約1.84秒にPChannel 10をSoloにすると、オルガンが止まり、後続のピアノも無音になった。ドラムは対照と同じ619.2 LSB RMSだった。[ミキサーの操作とCore Audioの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-release-timing.CD9yLrPa/occupied-controls-observed.json)
