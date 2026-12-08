# Sonic 7のBand切替と空きSlot

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion Sonic 7 VST3 7.5.10.1206。GM Modeの1台を使い、空きSlotに後続のGM音色を準備する経路を通常の再生と範囲WAVへ接続した。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#4-sonicの開始準備とband切替)

ProjectのSegment、Band、Pattern、Styleや参照Projectから使用PChannelを調べ、ch 10はGMドラム用に確保する。割り当てられた空きSlotにはBandの音色識別子を持たせ、Note Onを音色に対応するSlotへ送る。Note Offは発音元で処理し、CC64、音量・パン・SendなどのMIDI制御、MuteとStopは同じPChannelの対象Slotへ送る。途中開始とループではノートとProgram Changeの両方にBandの音色識別子を引き継ぐ。準備時は元のSlotのミキサー値を公開VST3パラメーターから引き継ぐ。[Sonicの先読み計画](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [SlotごとのMIDI配送](../../apps/desktop/src/playback/PluginRack.cpp) · [途中再生で復元するMIDI状態](../../modules/engine/src/renderer.cpp)

空きSlotの準備前にMultiを保持し、Projectにはその状態を保存する。停止中にネイティブエディターを開くかMultiを書き出すときは、準備前の状態を復元する。明示した追加出力やSlot固有のオートメーションがある構成は、現在の出力とパラメーター割り当てを維持するために同一Slotの切替を使う。音色名付きのピアノからオルガンへ切り替える別の曲を再生して保存し、ProjectのVST3コンポーネント状態が準備前とバイト一致することを確認した。[保存前後のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-band-switch.O1bQZU91/saved-multi-check/saved-state.json)

## 実機での音声照合

PChannel 16のC3をオルガンで鳴らし、2秒のBand境界で同じPChannelにピアノのE♭4を入れた。オルガンの鍵盤は2.167秒で離し、ペダルは約2.700秒で解除した。3.167秒からGMドラムの対照を置いた。48 kHzの全区間WAVから、左右のうち左の比較成分を照合した。

| 条件 | 2.03〜2.14秒のC3 | 同じ区間のE♭4 |
| --- | ---: | ---: |
| オルガンのみ | 77.50 | 0.15 |
| ピアノのみ | 4.91 | 430.30 |
| 空きSlotを使うRelease | 69.79 | 430.37 |
| 従来の同一Slot切替 | 94.07 | 39.16 |

周波数成分はHann窓をかけ、窓内サンプル数で割った大きさ。オルガンのC3は鍵盤を離した後もペダル下で残り、解除後の2.78〜2.91秒には0.01以下になった。Core Audio callbackの通常再生、Band境界からの途中再生、1回折り返したループでも、オルガンの保持とピアノの初音を確認した。tick 2,688〜5,376の範囲WAVでも両方の音を確認した。全Slot使用時のGMドラムの対応区間は、空きSlotを使う曲と左チャンネルの最大差1 LSBだった。

## 空きがない場合

この時点のReleaseは、16パート使用時に通常のProgram Changeを同じSlotへ送った。オルガンを保存したMultiから始めた試験では、境界直後も、次のノートまで6秒間隔を取った場合も旧音色が鳴った。同じ曲を工場GMの状態から始め、曲頭でオルガンを読み込んだ対照では、6秒後のノートはピアノだった。後続の変更で、鍵盤とサステインの解除後に十分な休符がある場合に再送できるようにした。[同一Slotの休符を使った切替](halion-expansion-sonic-occupied-rest-2026-12-08.md)

Releaseの全CTest 163件が通過した。回帰試験では同音高で重なったNote Off、CC64解除、Stop、Mute、途中開始時のProgramとSend、ドラムSlotの保持を確認した。実音の聴取は統合受入に残る。[PCMの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-band-switch.O1bQZU91/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-band-switch.O1bQZU91/ctest-storage.log)
