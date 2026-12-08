# Sonic 7の再生準備と保存済みMultiの再利用

保存時と異なるGM音色での途中開始は、後続のReleaseで修正した。[再現と修正の記録](halion-expansion-sonic-mid-start-2026-12-08.md)

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion Sonic 7 VST3 7.5.10.1206。Projectで指定した単体Programと開始位置のGM音色を並行して準備する。準備を終えてProjectを保存すると、対象Slot・PChannel・GM番号と登録名をMultiと一緒に記録する。別起動時はプラグインの版とID、保存状態、配線、登録名、単体Programの優先を照合して再利用する。新しい音色を要求する経路では従来の約5秒の準備時間を保つ。[Sonicの利用ガイド](../guides/halion/sonic.md#再生前の音色準備) · [準備とWAV書き出し](../../apps/desktop/src/appearance/PluginInstruments.cpp)

## 開始までの計測

同じProjectにPChannel 2の単体ProgramとPChannel 16のGM 017 Drawbar Organを用意し、C3のノートを開始tick 0に置いた。tick 3072でPChannel 16をGM 001 Acoustic Grand Pianoに切り替え、同じ音高と強さのノートを置いた。Projectを開いた直後のPlayと、ラックの復元から6秒後のPlayをそれぞれ5回測定した。比較用ビルドにも同じ計測処理を入れた。各条件で最初のノートはオルガンであることを48 kHzのCore Audio callbackの収録から照合した。

| 条件 | 起動からProject表示までの中央値 | Project表示からラック準備までの中央値 | Playから最初のPCMまでの中央値（最小〜最大） |
| --- | ---: | ---: | ---: |
| 変更前、直後にPlay | 0.224 s | 3.148 s | 13.197 s（13.165〜13.304 s） |
| 変更後、直後にPlay | 0.213 s | 3.440 s | 8.478 s（8.246〜8.584 s） |
| 変更後、準備済みMultiを復元して直後にPlay | 0.212 s | 3.102 s | 3.134 s（3.115〜3.217 s） |
| 変更前、準備後にPlay | 0.219 s | 3.191 s | 12.50 ms（11.82〜13.62 ms） |
| 変更後、準備後にPlay | 0.222 s | 3.432 s | 7.28 ms（6.18〜10.90 ms） |

ラック準備と音色準備が重なる条件では、ラック準備欄の時刻に単体Programの準備も含まれる。変更後の2種類の直後Playで、Transport開始と最初のPCMは同じ監視周期で観測された。秒数はこのProjectとMacでの観測値。[計測JSONと周波数成分](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-start.Y6XN1H/verified.json)

## 初音、停止とファイルの確認

- オルガンを保存したMultiを復元すると、鳴る音色と `S16 Program Change` の値が一致しないことがある。変更前と並行準備を接続した版の双方で、tick 3072からピアノを要求して約5秒待ってもオルガンが鳴ることがあった。Sonicが現在報告している値と同じ値を書いた場合は、その要求を準備済みの音色として保存しない。オルガンの番号を無音のブロックで一度処理してからピアノを要求する試作では、tick 3072と3073でピアノに変わった回と、同じ条件でオルガンが残った回があった。この試作は取り下げ、保存時と異なるGM音色での途中開始は継続調査とした。比較したC3の第5倍音は、最大成分に対してピアノ約0.198、オルガン約0.001だった。[以前のProgram Change表示の観測](halion-sonic-preload-2026-12-07.md) · [Program Changeを送る処理](../../apps/desktop/src/playback/PluginRack.cpp)
- 読み込み中に止めた試行ではTransportが始まらず、収録は無音だった。同じProjectの連続2回のPlayで発音し、どちらもStop後はピークが0になった。
- 単体Programの更新時刻を変更した試行と、保存されたプラグイン版を変更した試行では準備待ちが復活し、初音はオルガンだった。GMだけのProjectでも保存済みMultiで約5秒のGM準備が省かれた。
- 独立したラックでtick 0〜1024とtick 96〜768をそれぞれWAVへ書き出し、両方でオルガンを確認した。範囲書き出しも先頭から処理して指定範囲を切り出す。再試験で収録終了時刻に到達せず、実行上限に達した1回は計測表に含めていない。演奏中の空きSlotを使った切替は後続の試験で照合した。[空きSlotを使ったBand切替](halion-expansion-sonic-band-switch-2026-12-08.md)

Releaseの全CTest 163件が通過した。旧Projectの読込、GM登録名の変更、保存済み音色の復元とその後のProgram Changeを回帰試験に含めた。[CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-start.Y6XN1H/ctest-commit.log) · [検証ファイルのチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-start.Y6XN1H/SHA256SUMS)
