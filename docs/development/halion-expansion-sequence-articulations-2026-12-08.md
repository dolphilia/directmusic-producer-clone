# Sequenceの名前付き奏法

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#5-奏法を名前で選ぶ)

## 編集と再生

Sequenceパートの **音色セットの操作 → シーケンスの奏法…** で、現在のBand音色に対して奏法名、MIDIキーまたはCC、値を登録する。キースイッチは押してすぐ離す方式と保持型を選べる。保持型は解除位置も置ける。対象PChannel、音色参照、名前、値と時刻をSequenceトラックに保存する。音色参照と現在のBandが一致しない配置は一覧に残り、その位置では配送を保留する。単体ProgramのパスをProjectと一緒に移動した場合は、Bandと奏法の両方の参照を移す。

同時刻ではBand、奏法、演奏ノートの順で処理する。途中開始とループでは、その時点の音色に対して有効な奏法を復元する。交代、停止、Muteは保持型のキーを発音元のSlotで解除する。Sonicの空きSlotやHALionのポートBを使う場合も、曲のノートと同じProgramのSlotへ送る。奏法のメッセージは共有音源に送る。[保存形式](../../modules/formats/src/sequence_articulation.cpp) · [再生順序と途中開始](../../modules/engine/src/renderer.cpp) · [Slot配送](../../apps/desktop/src/playback/PluginRack.cpp)

## 通常Releaseの照合

Sonic 7でPChannel 1の **[GM 002] Bright Acoustic Piano** に、CC11の値32と127を **Soft expression** と **Full expression** として登録した。tick 0と3072に置き、画面から保存した。別起動の編集画面で名前、設定、時刻、Bandとの一致を確認し、通常Releaseで48 kHz WAVを生成した。

| 同じProjectの比較区間 | 奏法を追加する前の左RMS | 追加後の左RMS |
| --- | ---: | ---: |
| 最初のピアノ（0.16〜0.43秒） | 1,245.45 LSB | 131.57 LSB |
| 後続のピアノ（4.05〜4.42秒） | 1,508.48 LSB | 1,508.48 LSB |

[保存後の画面](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulations.dNdlxuSX/sonic-sequence/restored-ax.txt) · [SonicのWAV比較](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulations.dNdlxuSX/sonic-sequence/verified.json)

HALion 7では、工場音色 **Harpsichord Key Switch** をBandに置いた。MIDIキー22、23、24、25のそれぞれについて、tick 0に押してすぐ離す奏法を1件だけ保存した比較用Projectを作り、通常Releaseで個別に開いてWAVを生成した。ノートはすべてMIDIキー60、ベロシティ90。同じ3音目の左RMSは、キースイッチなしで886.86 LSB、キー22で1,336.50、キー23で1,078.03、キー24で1,438.89、キー25で887.90だった。キー22〜24では4音目も同様に波形が変わり、スイッチを離した後も切り替えた奏法が続くことを確認した。[HALion 7のWAV比較](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulations.dNdlxuSX/single-keys-verified.json)

ReleaseのCTestは164件通過した。保存形式とProject移動、同時刻の順序、Program不一致時の抑止、途中開始、ループ、Sonicの別Slotからのキー解除を回帰試験に含めた。Sonicのキースイッチ、両製品のBand切替・途中開始・ループでのキースイッチの発音照合、物理出力の録音・聴取は追試する。[CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulations.dNdlxuSX/ctest-final.log) · [保管資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulations.dNdlxuSX/SHA256SUMS)
