# Sonic 7の保存済みMultiからの途中再生

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion Sonic 7 VST3 7.5.10.1206。Slot 16にGM 017 Drawbar Organを保存し、曲途中でGM 001 Acoustic Grand Pianoを要求すると、オルガンが残る条件を調べた。[前回の再生準備と再現条件](halion-expansion-sonic-start-2026-12-08.md#初音停止とファイルの確認)

## 独立ホストでの再現

ProducerのProjectに保存したGM Modeの音源状態を、エディターを開かずに同じ版のSonicへ復元した。Slot 16がオルガンを鳴らしていても、公開VST3パラメーターの `S16 Program Change` は0を返した。値0を送り、音声処理とメッセージ処理を約4.7秒続けた後も、初音はオルガンで、VST3コンポーネントの保存状態は変更を送らない対照と一致した。

値16または1を別の音声ブロックで処理し、約250 msまたは約2秒後に値0を送った各条件では、ピアノの初音が鳴った。最初に送る値には、保存済みの音色と同じ番号と、別の番号の双方を用いた。判定には48 kHzで収録したPCMの倍音と、ピアノ・オルガンを個別に復元した対照を用いた。[独立ホストの照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-gm-restore.GAUFwA5S/independent-verified.json)

## Producerでの修正

開始位置の要求が現在のパラメーター値と等しく、保存済みの準備結果を再利用できないときは、同じSlotに別の値を送る。音声処理が進み始めてから500 ms以上経過した後に、目的の値を送る。約5秒の読み込み待ちは、目的の値を音声処理へ渡した時点から計る。途中でカーソルやProjectを変えたときは古い開始要求を無効にする。開始位置の音色を収めたMultiが再利用できる条件では、従来どおりProgram Changeを送らずに開始する。通常の途中再生、音色ブラウザーの試聴、独立したWAV書き出しで同じ準備処理を使う。[Program Changeの処理](../../apps/desktop/src/playback/PluginRack.cpp) · [再生開始の待機](../../apps/desktop/src/Main.cpp)

## Releaseでの照合

同じProjectを別起動し、PChannel 16でC3を鳴らした。曲頭はオルガン、tick 3,072のBand変更以降はピアノ。最初のC3の第5倍音は最大成分比でオルガン約0.00065、ピアノ約0.198だった。時間は48 kHzのCore Audio callbackで最初のPCMを観測するまで。

| 開始条件 | 初音の照合 | Playから初音まで |
| --- | --- | ---: |
| Project表示直後にBand境界から開始 | 5回ともピアノ | 中央値8.667秒（8.636〜9.565秒） |
| Project表示直後にBand境界の1 tick後から開始 | 3回ともピアノ | 中央値8.793秒（8.791〜9.038秒） |
| 開始音色の準備後にBand境界から開始 | ピアノ | 11.95 ms |
| 保存した音色を使う曲頭から開始 | オルガン | 3.300秒 |
| 保存済み音色の記録を外したMultiでBand境界から開始 | ピアノ | 8.957秒 |
| 途中からの再生要求を準備中に取り消す | 無音。Transport開始なし | — |

独立したWAV書き出しでは、GM 001を曲頭に置いた作業コピーにオルガンのMultiを復元した。tick 0〜1,024と96〜768のWAVで初音はピアノだった。Releaseの全CTest 163件が通過した。回帰試験では準備済みの音色へ余分な変更を送らないことと、別の値を処理してから目的の値を送る順序を照合した。後続の試験ではエディターでMultiを入れ替えた直後の再生と、演奏中の空きSlot切替も確認した。[エディターでのMulti変更](halion-expansion-sonic-editor-multi-2026-12-08.md) · [空きSlotを使うBand切替](halion-expansion-sonic-band-switch-2026-12-08.md) · [比較収録と各試行の計測JSON](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-gm-restore.GAUFwA5S) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-gm-restore.GAUFwA5S/ctest-product.log)
