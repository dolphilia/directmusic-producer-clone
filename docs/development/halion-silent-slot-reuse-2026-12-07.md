# HALion 7の休符を使ったBand音色切替

2026-12-07。macOS 15.8.3 arm64 Release、JUCE 9.0.5、HALion 7 VST3 7.5.10.1206。ポートBの15スロットを使い切った場合に、演奏中の休符を使ってポートAの既存スロットへ次のProgramを読み込む。[標準音源の計画](../plans/macos-halion-default-synthesizer-plan.md#4-先読みと演奏中の切替をつなぐ) · [通常のポートB切替](halion-band-slots-2026-12-07.md)

## スロットの状態と出力

独立SDKホストのB2で `All Bars` を鳴らした。ノートの押下中にLuaで `Slot.Voices` を読むと、Controller側とProcessor側のどちらも0を返した。Processor側の試験WAVのピークは左右0.315／0.299。Processor用の `getUsedVoicesOfSlot()` は呼び出したProgramが属するスロットの声数を返す仕様で、B1のローダーから任意のスロットを指定する引数はない。[HALionのSlotクラス](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/Slot.html) · [getUsedVoicesOfSlot](https://steinbergmedia.github.io/halion-script-api/HALion-Script/pages/getUsedVoicesOfSlot.html)

アプリでは、対象パートの旧Programの最後のNote Offから新Programの最初のノートまでに休符がある場合を候補にする。対象スロットの鍵盤とCC64が解除され、HALionのMaster出力が左右とも連続50 ms以上、絶対値0.0001以下になったときに、作成済みのロード要求を送る。割当完了の応答を確認し、32,768フレームの音声処理を経てから次のノートを通す。48 kHzでは約683 msの処理に当たる。必要条件を満たせない場合は旧音を止めず、切替先の発音を見送る。WAVは理由を表示して中止する。[ラックの出力とノート追跡](../../apps/desktop/src/playback/PluginRack.cpp) · [Bandの準備と読み込み](../../apps/desktop/src/appearance/PluginInstruments.cpp)

再利用の対象は、繰り返しや演奏中の参照切替のないSequence主体のSegmentで、1つのAスロットにつき1回。別パートの音や残響でMasterが静かにならない場合も見送る。ループ、Style／Pattern、Script、再割当を含む曲では、既存のポートBを使う。再利用が必要な範囲WAVでは、曲頭から実時間に合わせて音声処理し、選択範囲だけを書き出す。途中からのライブ再生で事前準備または休符を確保できない音色には容量不足を表示する。異なるサンプル・機器のロード時間は試行ごとに変わる。

## Releaseの照合結果

試験Segmentでは16パートそれぞれに切替先を設定した。A16で曲頭のGMピアノ、B2で1.125秒の `All Bars`、再利用したA16で6秒の `All Bars` を鳴らした。WAVは48 kHz・ステレオ・16 bitで出力した。

| 条件 | 結果 |
| --- | --- |
| 全区間7秒、336,000フレーム | A16の新音色が予定位置から14フレーム（約0.29 ms）後に30 LSBを超え、最大9,740 LSB |
| 5.5〜7秒の範囲、72,000フレーム | WAV内の0.5秒から16フレーム（約0.33 ms）後に30 LSBを超え、最大10,668 LSB |
| 切替先をポートBに先読みする対照 | 冒頭ピアノの差は最大1 LSB。オルガンの第1〜16倍音の対数振幅の類似度0.983。線形振幅では0.679で、帯域ごとの強度には差があった |
| 再利用した全区間と範囲WAV | 同じオルガンの第1〜16倍音の線形強度の類似度0.993 |
| A16のCC64を保持、または別パートの持続音が休符に重なる | 新音色が初音までに準備できなかったことを表示し、WAVの公開を中止 |
| 15個の切替用スロットに収まらず、再利用の候補を作れない | 使用できる休符がないことを表示し、WAVの公開を中止 |

通常のPlayから、48 kHzのCore Audio callbackで、6秒の切替直前5.91秒のブロックピーク0.0000066、切替後6.31秒のブロックピーク0.243を観測した。アプリのSoundFont／DLS発音は0フレーム。物理出力の録音・聴取は実施していない。回帰試験では鍵盤保持、CC64保持、Masterの残響、別Segmentからの要求、割当応答前の発音見送りと応答後の配送を照合し、Releaseの全CTest 161件が通過した。[ラックの回帰試験](../../tests/plugin_rack_tests.cpp)

## 保存済みMultiからの復元

再利用後にSave Projectし、A16の保存状態を次の再生で再確認するように記録した。別起動の初期試験では、復元したMultiの休符中にピーク約0.00004が残り、初期の0.00001の判定値では6秒のノートを発音できなかった。鍵盤とペダルの判定を保ち、実測に合わせてMasterの判定値を0.0001に調整した。

保存済みProjectから取り出したVST3状態を独立SDKホストに読み込むと、従来と同じロード用パラメーター名を取得できた。本体では最初の問い合わせで名前が得られない試行があり、コントローラーから現在の名前を照会し、公開されるまで音声処理とメッセージ処理を続けるようにした。同じ保存済みProjectの別起動から5.5〜7秒のWAVを書き出し、6秒に対応する位置から14フレーム後の発音とピーク11,254 LSBを確認した。[VST3の名前の取得](../../cmake/patches/juce-vst3-midi-ports.patch) · [準備処理](../../apps/desktop/src/appearance/PluginInstruments.cpp)

別起動のCore Audio診断でも曲頭のピアノと1.125秒のオルガンが鳴った。切替直前5.96秒のブロックピークは0.0000285、切替後6.23秒は0.250。起動後にラックが操作可能になるまで3.89秒、A16の開始音色を復元してTransport開始と最初の出力を観測するまで5.92秒だった。起動直後にPlayを要求した試行では、ラックが使えるまで4.01秒、Transport開始と最初の出力まで6.07秒だった。

## Program TableのPreload

11月24日のGUIで設定した常時プリロードとオンデマンドの試験では、今回と同じHALion版で切替時間の差を確認できなかった。今回のLua試験で未割当Programに `PreloadLevel=32` を書いた場合も、約5.8秒後の `PreloadedBytes` は0で、割当直後のノートは無音だった。このため、今回の実装は割当完了と音声処理を待つ。[GUIで設定したPreloadの対照試験](halion-7-followup-2026-11-24.md#音色切り替えと保持音) · [LuaからのPreload試験](halion-band-slots-2026-12-07.md#program-tableの先読みパラメーター)

Project、WAV、Lua・SDK試験、Core Audio診断、ビルドと全CTestの記録を保管し、132ファイルのSHA-256を照合した。[検証資料](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-silent-slot-2026-12-07.4ogiM7VS) · [PCMの数値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-silent-slot-2026-12-07.4ogiM7VS/verified-pcm-final.json) · [チェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/scratch/halion-silent-slot-2026-12-07.4ogiM7VS/SHA256SUMS)
