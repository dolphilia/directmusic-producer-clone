# Sonic 7エディターでMultiを変更した直後の再生

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion Sonic 7 VST3 7.5.10.1206。PChannel 16の曲頭にC3を置いたGM ModeのProjectで、Bandが **[GM 001] Acoustic Grand Piano** を指定する。比較用Multiには同じSlot 16に **[GM 017] Drawbar Organ**、Slot 2に確認用の別音色を入れた。[以前の途中再生の検証](halion-expansion-sonic-mid-start-2026-12-08.md)

## エディターでの再現

標準音源エディターを開いたまま曲頭を再生し、ピアノが準備されたことを確認して停止した。比較用の `.vstpreset` をSonicのMulti欄へドラッグすると、画面上でSlot 16はオルガンに変わった。直後に同じ曲を再生すると、約11.7 msで発音したが、C3の第5倍音は最大成分比で約0.00048となり、オルガンの対照と一致した。最初の再生で確認したピアノは約0.198だった。[SteinbergのMulti読み込み手順](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/managing_sounds/multis_loading_t.html)

## 再生準備の扱い

Sonicはエディター内のMulti読込時にVST3の `IComponentHandler2::setDirty` を呼び出す。JUCEはこれを `nonParameterStateChanged` として通知する。Producerが送ったProgram Changeの完了時にも同じ通知が届いた。

標準音源エディターが表示されている間は、前回の準備完了後に状態変更の通知が届いていれば、次の再生要求でGMと単体Programの準備結果を破棄する。Bandが指定した音色を再び準備し、その完了時点の通知を控える。従来どおりエディターを閉じたときも準備結果を破棄する。[再生準備とエディターの状態確認](../../apps/desktop/src/appearance/PluginInstruments.cpp) · [VST3からの通知の記録](../../apps/desktop/src/playback/PluginRack.cpp)

## 修正後の照合

画面操作は、通常Releaseと同じ音源処理にPCM採取を加えた観測用アプリで確認した。Multiを読み込む操作を2回行い、それぞれSlot 16がオルガンと表示されたことを確認してから再生した。Playから48 kHz Core Audio callbackの最初のPCMまでを計測し、C3の第5倍音を対照と比較した。

| 条件 | 初音 | Playから初音まで |
| --- | --- | ---: |
| 修正前。Multi変更後にエディターを表示したまま再生 | オルガン | 11.7 ms |
| 修正後。Multi変更後にエディターを表示したまま再生 | ピアノ | 5.513秒 |
| 修正後。変更せずにエディターを表示したまま再再生 | ピアノ | 13.0 ms |
| 修正後。Multi変更後にエディターを閉じて再生 | ピアノ | 5.419秒 |

確認用のSlot 2の音色は維持され、Bandで指定したSlot 16はピアノになった。保存したProjectを通常Releaseで別起動して曲頭を再生した場合と、tick 96〜768の範囲WAVもピアノだった。修正後のReleaseはCTest 163件が通過した。物理出力の録音と聴取は統合受入で扱う。[修正前の通知とPCM](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-editor-multi.xi6ughLu/notifications/verified.json) · [修正後の画面とPCM](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-editor-multi.xi6ughLu/fixed/verified.json) · [別起動の再生](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-editor-multi.xi6ughLu/fixed-reopen/verified.json) · [範囲WAV](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-editor-multi.xi6ughLu/fixed-reopen-range/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-editor-multi.xi6ughLu/fixed-ctest.log) · [保管資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-editor-multi.xi6ughLu/SHA256SUMS)
