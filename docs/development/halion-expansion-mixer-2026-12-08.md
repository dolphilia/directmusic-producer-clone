# HALionの16パートミキサーとSequence CC

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7とHALion Sonic 7のVST3 7.5.10.1206で確認した。現行の4小節と16パートの試験曲を対照にした。[実施計画](../plans/macos-halion-integration-expansion-plan.md) · [実装前の比較基準](halion-expansion-baseline-and-automation-2026-12-08.md)

## 操作と保存

- **表示 → HALion ミキサー** に、16本のPChannel、音色、Band、音量、パン、Mute／Soloを表示する。Segmentではカーソル位置のBandとトラックグループを参照し、Bandエディターを開いている場合はそのBandを直接編集する。音量とパンの入力は、既存のBand編集と同じ値・フラグを保存する。DLSや個別プラグインの行には割り当ての状態を示す。[画面](../../apps/desktop/src/appearance/HalionMixerWindow_mac.mm) · [編集経路](../../apps/desktop/src/Main.cpp)
- ミキサー下段の **CCを設定** は、選択したSequence Partのカーソル位置にCC7、10、11、91〜94の点を作る。同じ位置の点は置換操作で更新し、既存カーブと重なる場合はSequenceのCCレーンで確認できる。Mute／Soloは **出力の状態** と同じPChannelを操作し、再生前の指定も受け付ける。[操作手順](../guides/halion/mix.md) · [出力状態](../../modules/engine/src/output_status.cpp)
- **Multi・エフェクト…** は共有ラックのエディターにつながる。**HALion オートメーション…** は、HALion 7で公開パラメーターを選ぶ。共有AUXのMixはここで公開パラメーターに割り当て、パートのSendはSequenceのCCで編集できる。[パラメーター選択と送信の実測](halion-expansion-baseline-and-automation-2026-12-08.md)

## 照合

Releaseの製品コードを使う検証アプリで、16パート曲の全行の表示と、両製品の4小節曲で入力欄、CCの設定、Mute／Soloの切替を操作した。Band編集のUndo／RedoはProjectの文書履歴を通して確認した。保存したSegmentのBandにはピアノのPChannel 1で **Vol 22／Pan 0**、ドラムのPChannel 10で **Pan 127** と各設定フラグ、Sequenceには **6,144 tickのCC11＝0** が入った。

製品Releaseを別起動して、保存後の両Projectから48 kHzステレオWAVを書き出した。両製品で、曲頭のピアノC4の左成分は対照の **1,461.65** から **57.39 LSB** に下がり、右成分は **1.21 LSB**。CC11の点より後は左が **0 LSB** で、右のドラムは **4,082.64 LSB RMS** だった。6,144 tickからの範囲WAVは、384,000フレームの全区間WAVの後半192,000フレームとサンプル単位で一致した。Core Audio callbackのピークは両製品で **0.49517** だった。[照合結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-mixer.yT99Dk/verified.json) · [16パートの画面](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-mixer.yT99Dk/recheck/integrated/native.png) · [製品バイナリのSHA-256](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-mixer.yT99Dk/app-sha256.txt) · [証拠のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-mixer.yT99Dk/SHA256SUMS)

Releaseの **project_session、plugin_shared_midi_channels、controller_render、transport_mutes、transport_audio_path、transport_launch_cancel** は全6件通過した。再生前のMuteが初音を抑えることと、未発音のPChannelをSoloにできることを既存の出力試験に加えた。ミキサーから変更したMuteとSoloは出力の状態からも読み出せることを検証した。後続の試験では、HALion 7のポートBへの切替と、Sonicの名前付きパラメーター、共有Reverb、途中再生と折り返しを照合した。[ミキサー操作と出力の状態の検証コード](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-mixer.yT99Dk/app-probe-option.inc) · [SonicのパラメーターとReverb](halion-expansion-sonic-automation-2026-12-08.md) · [専用レーンの途中再生と折り返し](halion-expansion-parameter-lanes-2026-12-08.md)
