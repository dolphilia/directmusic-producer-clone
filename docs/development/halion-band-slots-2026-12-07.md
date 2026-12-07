# HALion 7のポートBとBand境界の切替

2026-12-07。macOS arm64 Release、JUCE 9.0.5、HALion 7 VST3 7.5.10.1206。既定音源のA1〜A16に加え、同じインスタンスのB2〜B16へ後続Bandで使う音色を先読みする。B1にはアプリのロード用Programを置く。Projectの状態にポートBの準備済み音色を保存し、配線はBandの音色参照に基づき別起動で再構成する。[標準音源の計画](../plans/macos-halion-default-synthesizer-plan.md#4-先読みと演奏中の切替をつなぐ)

## VST3イベントの配送

固定JUCEのVST3変換ではイベント入力バスが0に固定されている。macOSの製品とラック回帰試験のVST3変換に限り、ビルド時のオーバーレイで時刻順に2つの入力バスを処理する。ポートBのCCは `IMidiMapping` にバス番号1とMIDIチャンネルを渡して割り当てる。公式C APIでCC7、11、64、120、121、123のパラメーターIDを取得し、A1とB2で別のIDを確認した。B2への `All Bars` の読込は独立SDKホストで完了応答と、ピーク左0.321／右0.306のPCMを得た。[JUCEと公式SDKの先行比較](halion-vst3-sdk-juce-2026-12-07.md) · [JUCEの変更](../../cmake/patches/juce-vst3-midi-ports.patch) · [SteinbergのIMidiMapping](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/classSteinberg_1_1Vst_1_1IMidiMapping.html)

ノート開始時のProgramを内部のMIDIメッセージに持たせ、再生時にVST3のスロットを選ぶ。Note Offは開始時のノートIDと演奏レイヤーを使い、元のスロットへ届ける。CC64の解除、Mute、停止は、そのPChannelが使う両ポートに及ぶ。途中開始で再現する保持音にも開始時のProgramを使う。MIDI機器とSMFに送るMIDIデータは従来どおり。[BandのProgram識別](../../modules/formats/src/band.cpp) · [演奏中の配送](../../modules/engine/src/renderer.cpp) · [プラグインのラック](../../apps/desktop/src/playback/PluginRack.cpp)

## 照合した条件

- 同じ音高が重なる境界で、分割した2つの物理スロットに対して1回の `processBlock` を使い、A1のNote Off、B2のCC64解除と停止を回帰試験で照合した。途中開始時の保持音と、ループで最初のBandへ戻る際のスロットも照合した。
- `All Bars` をポートBに置いた48 kHzのCore Audio演奏を短いBand切替の直後に停止し、再演奏した。有信号は最初の再生28,667フレーム、再演奏と合わせて57,339フレーム。最大ピークは0.36174、停止後の各ピークは0。物理出力の録音・聴取は未実施。
- `Save Project` で `PreparedPortBProgram` とプラグインの全体状態を保存し、別起動で同じProjectの演奏と範囲WAVを確認した。診断では、保存前の起動直後のPlay要求から最初にラックが使える時点まで38.05秒、演奏開始まで40.67秒。別起動でラックが使える時点から演奏開始まで約31 msだった。機器とVST3の初期化時間はこの約31 msより前にかかっている。
- 1秒で切り替わるPChannel 1の全区間WAVでは、切替前のピアノが、同じノートを単独で鳴らした対照と最大1 LSB差だった。ピアノのCとオルガンのGを重ねた区間では、1.1〜1.4秒の基音振幅がそれぞれ257と319 LSB。ピアノのNote Off後の1.68〜1.95秒では、Cが8 LSBへ下がり、Gは210 LSBで続いた。
- B2のピアノで、Note Off後の1.30〜1.45秒のRMSはペダルあり1,196 LSB、ペダルなし268 LSB。CC64を解除した後の1.6〜1.8秒は17 LSB。同じ音高が重なる位置からの範囲WAVでは、以前の絶対ピーク11 LSBに対して11,702 LSB。保存後の別起動も11,660 LSBで、両方とも範囲先頭から信号があった。[先読み段階の範囲WAV](halion-start-preload-2026-12-07.md#途中位置からのwav)
- 最初のブロックで、音が出ていないスロットにも送っていたAll Sound Offが、0フレーム開始のピアノを約10 msで途切れさせた。実時間に合わせて書き出しても再現し、最初のブロックで不要な停止を送る処理を外すと解消した。既存の高速書き出しで再照合し、全CTest 161件が通過した。

B2〜B16の15個に収まらない音色がある場合、開始位置で必要な候補を優先し、再生画面に状態を出す。16個の切替先を含む作業コピーでは、範囲WAVは容量不足を明示して中止し、ProjectとSegmentの内容は保持された。空白区間を使ったスロットの再利用は第4段階の残作業。ポートBに対応するロード用Programを含む既定HALion状態から利用する。

## Program Tableの先読みパラメーター

Luaの `parameterDefinitions` で、`PreloadLevel`、`DesiredPreloadLevel`、`PreloadedBytes` を取得した。GMピアノの `DesiredPreloadLevel` の既定値は32。未割当のProgramへ `PreloadLevel=32` を書くと値は変わったが、約5.8秒後も `PreloadedBytes` は0だった。B2へ割り当てた直後は対照と同じ1,490,944バイトになった。割当要求から2ブロック後に送ったノートは両条件で無音だった。割り当てた状態で十分待つ対照は発音した。確認できたLuaパラメーターは、曲中にスロットを即時転用する根拠にはできない。HALion画面にあるProgram Tableの `Preload` 操作との対応は引き続き確認する。[Luaのパラメーター定義](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/ParameterDefinition.html) · [Program Tableの仕様](https://www.steinberg.help/r/halion/7.5/en/halion/topics/program_table/program_table_r.html)

Project、PCM、C APIとLuaの試験、ビルドとCTestの記録60点を保管し、SHA-256を照合した。[検証資料](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-band-slots-2026-12-07.VhWMWnnj) · [PCMの比較結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-band-slots-2026-12-07.VhWMWnnj/pcm-comparison.txt) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-band-slots-2026-12-07.VhWMWnnj/SHA256SUMS)

後続のReleaseでは、休符中のAスロット再利用、ペダルと持続音が残る場合の見送り、保存・別起動と範囲WAVを照合した。[休符を使った切替の記録](halion-silent-slot-reuse-2026-12-07.md)
