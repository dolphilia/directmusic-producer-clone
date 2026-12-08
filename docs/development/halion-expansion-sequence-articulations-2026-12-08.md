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

ReleaseのCTestは164件通過した。保存形式とProject移動、同時刻の順序、Program不一致時の抑止、途中開始、ループ、Sonicの別Slotからのキー解除を回帰試験に含めた。[CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulations.dNdlxuSX/ctest-final.log) · [保管資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulations.dNdlxuSX/SHA256SUMS)

## キースイッチでのBand切替と再開

Sonic 7の工場音色一覧から同じ **Harpsichord Key Switch** をSlot 1に選び、MultiごとProjectに保存した。検証用コピーでは、そのSlotの音色を保持するために試験用の2番号をホストのGMリストから外した。PChannel 2は実際のGMピアノからオルガンに切り替えてピアノへ戻した。HALion 7のPChannel 1はBandから工場音色のハープシコードとピアノを切り替えた。両方のProjectでキー22と24を登録し、MIDIキー60、ベロシティ90を並べた。tick 3072で変化する設定とキー22を維持する対照を各々別起動し、48 kHz WAVで比べた。異なるBandが有効な位置に置いたハープシコード用キー23を除いた版も生成した。

| 比較条件 | HALion 7 | Sonic 7 |
| --- | ---: | ---: |
| tick 3072でキー24を適用したノートと、キー22を維持した対照の波形差 | 0.492 | 0.476 |
| 適用対象が異なるキー23を置いた版と除いた版 | WAVがバイト一致 | WAVがバイト一致 |
| tick 3840からの途中再生と、全区間のキー24の対照の波形差 | 0.344 | 0.021 |
| 同じ途中再生と、全区間のキー22の対照の波形差 | 0.532 | 0.475 |
| 1回折り返した直後と、全区間のキー22の対照の波形差 | 0.063 | 0.018 |
| 同じ折り返し直後と、全区間のキー24の対照の波形差 | 0.629 | 0.423 |

波形差は差分の左RMSを対照の左RMSで割った値。途中再生は奏法を置いたtick 3072の後から始めた。ループでは手前のノートをキー24で演奏し、tick 1536へ戻ったノートがキー22で鳴ることをCore Audio callbackで照合した。HALion 7は終端近くに休符を追加した対照も採取した。物理出力の録音・聴取は統合受入で扱う。[PCM照合と比較用Project](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulation-playback.dNdlxuSX/continuity) · [波形差の計算結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulation-playback.dNdlxuSX/continuity/verified.json)
