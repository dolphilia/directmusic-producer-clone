# HALionのNote Expressionと奏法一覧の実機照会

2026-12-08。macOS 15.8.3 arm64、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。Producerとは別に、固定したSteinberg VST3 SDKで検証ホストをビルドした。Sonic 7の **Harpsichord Key Switch** を含むMultiと、HALion 7の音色を含む比較用Multiを保存し、SDKの `Comp`／`Cont` として復元した。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#5-奏法を名前で選ぶ) · [HALion 7のNote Expression](https://www.steinberg.help/r/halion/7.5/en/halion/topics/note_expression/note_expression_c.html) · [Sonic 7のNote Expression](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/note_expression/note_expression_c.html)

## 奏法とパラメーターの一覧

両製品で `IKeyswitchController` と `INoteExpressionController` を取得した。SonicのポートA、HALionのポートA／Bのch 1、2、10、16で、キースイッチ数は `0`、Note Expression数は `-1` だった。ホストが両インターフェースへの対応を `IPlugInterfaceSupport` で通知した条件と、HALion 7に同じ **Harpsichord Key Switch** をロード・保存し直した条件も同じだった。この工場音色は両製品でMIDIキーによる奏法切替ができ、Producerで名前とMIDIキーを手動登録できる。[キースイッチの発音照合](halion-expansion-sequence-articulations-2026-12-08.md) · [VST3のインターフェース](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstnoteexpression.h)

## 音符ごとの音量とパン

同じMIDIチャンネルにキー60、ベロシティ90の2音を約213 ms間隔で送り、VST3 Note Onに `noteId` 1001と1002を付けた。両方が鳴っているサンプル20,480で、標準の `kVolumeTypeID` または `kPanTypeID` に正規化値0を送った。操作なし、ID 1001、ID 1002、両ID、存在しないID 9999を別プロセスで収録した。48 kHz、ステレオ、24 bitのPCMを比較した。

| 製品と操作 | 対象IDを入れ替えた波形の差／操作なしのRMS | 2音を個別に変えた波形差の和と、両IDを変えた実測の誤差／操作なしのRMS |
| --- | ---: | ---: |
| Sonic 7 音量 | 0.736 | 0.000007 |
| Sonic 7 パン | 0.400 | 0.000009 |
| HALion 7 音量 | 0.899 | 0.000021 |
| HALion 7 パン | 0.935 | 0.000032 |

測定区間は操作後のサンプル26,112〜31,999。両製品でID 9999を送ったWAVは操作なしとバイト一致した。対象IDを選び分けた場合は波形が変わり、両IDを操作した結果は2件の波形差の和で再現した。各Note Offにも発音時と同じIDを指定した。HALion 7の **Harpsichord Key Switch** にも音量を送り、ID 1001と1002で異なる波形になることを確認した。[検証値とWAV](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-articulation-playback.dNdlxuSX/vst3-expression/verified.json)

## Sequenceでの編集と保存

Sequenceのノートを右クリックして **ノートエクスプレッション…** を開く。音高が同じで時間範囲が重なる音符は **Note** の選択欄に表示する。開始時刻・長さ・音高・ベロシティが一致する音符も個別に選べる。音符の先頭からの位置をtickまたはmsで指定し、**Volume** は0〜400%で100%が0 dB、**Pan** は−100〜100で0が中央。変更や削除を **Apply** で確定すると、編集中のSegmentの通常のUndo対象になる。

表現データはSequenceの `nexp` チャンクに保存する。既存の `evtl` のイベント形式とレコード幅を維持した。データのある音符にはトラック内で一意の識別子を保存し、挿入・移動・削除・貼り付けに応じて対応するイベントの位置を更新する。貼り付けた音符には別の識別子を割り当てる。短縮時は新しい終端以降の点を取り除き、Undoで復元できる。[保存処理](../../modules/formats/src/sequence_note_expression.cpp) · [Sequence編集](../../modules/formats/src/segment_edit.cpp)

通常のmacOS ReleaseでHALion 7の検証Projectを開き、同じ開始tick 384、長さ1,152 tick、MIDIキー60、ベロシティ90の2音を編集した。音符1に+384 tickでパン−50、音符2に+192 tickで音量80%を入力した。長さと同じ位置を入力すると拒否された。保存後に別プロセスから開き、双方の値を編集画面で確認した。独立したRIFF読み取り処理で `evtl` が編集前とバイト一致し、2つの識別子と値が `nexp` に入ったことを確認した。この時点のReleaseのCTestは165件すべて通過した。[再読込した音符1](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-edit.8eKLK9CM/reopened-note1-ax.txt) · [再読込した音符2](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-edit.8eKLK9CM/reopened-note2-ax.txt) · [保存データの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-edit.8eKLK9CM/verified.json) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-edit.8eKLK9CM/ctest.log)

## Producerへの接続設計

1. Sequenceで音符を選び、その音符に音量・パンの点を置く。保存する値の基準は音量の0 dBとパンの中央。音符の移動では点の相対時刻を保ち、短縮した場合は点を新しい範囲で照合する。コピー先では新しい音符IDを使い、取消し・Undo／Redo・別起動で音符と点を一緒に復元する。同じ時刻・音高・ベロシティの音が重なっても別々に編集できるようにする。
2. 譜面の音符IDと、発音ごとに割り振るVST3 `noteId` を分ける。同じ譜面の音符がループやSecondaryで再度発音するときも、その演奏とPlugin Slotの組に厳密に配送する。Note On、同フレームのExpression、発音時のSlotへのNote Offを順に扱う。発音途中から再生する場合は、新しい `noteId` でノートを起こしてその時点の値を復元する。
3. 標準HALionの既存VST3アダプターに、ID付きNote On／Offと `kNoteExpressionValueEvent` をまとめて渡す。HALion 7のポートBとSonicの別Slotでも同じ配送を使う。ID付きの発音は同音高が重なっても別々のイベントを送る。通常MIDI、外部MIDI、SoundFont、個別音源は既存の演奏経路を使う。音声コールバックに渡すイベントと対応表は初期化時に容量を確保する。[既存のVST3接続](../../apps/desktop/src/playback/Vst3MidiPorts.h) · [共有ラックの配送](../../apps/desktop/src/playback/PluginRack.cpp)
4. 音量とパンは確認済みの標準IDを使い、点の位置で値を適用する。HALionの奏法名の登録はMIDIキーとCCの手入力を使う。[音符ごとの編集手順](../guides/halion/sounds.md#sequenceの音符ごとに音量とパンを変える)

## 通常Releaseでの再生とWAV

同じPChannelのMIDIキー60、ベロシティ90の2音をtick 0と384に置き、tick 3072まで鳴らした。tick 576、1152、2304で音量またはパンを操作し、操作なし、1音目、2音目、両方を変えたProjectをそれぞれ別起動で書き出した。HALion 7は **Harpsichord Key Switch**、Sonic 7は **[GM 002] Bright Acoustic Piano**。Band切替の試験ではtick 1920でHALion 7は **[GM 002]**、Sonic 7は **[GM 017]** に替え、3音目を同じ音高で鳴らした。WAVは48 kHz、16 bit、ステレオ。[実測値とWAVのハッシュ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-play.ih2fse7O/verified.json)

| 比較条件 | HALion 7 | HALion Sonic 7 |
| --- | ---: | ---: |
| 音量の対象を1音目と2音目で入れ替えた波形差 | 0.908 | 1.989 |
| パンの対象を1音目と2音目で入れ替えた波形差 | 1.333 | 0.653 |
| 個別に変えた差の和で両方を変えた結果を再現したときの誤差。音量／パン | 0.0040／0.0017 | 0.0042／0.0011 |
| Band切替後に鳴り続ける音への操作と、切替なしで同じ音を操作した場合の差。1音目／2音目 | 0.014／0.011 | 0.014／0.014 |
| 途中再生でのRMS。操作なし → 1音目の音量を変更 | 339.0 → 169.6 | 824.7 → 412.3 |
| ループ折り返し直後のRMS。同じ対照 | 355.3 → 180.9 | 836.9 → 418.5 |

波形差は差分のRMSを対照のRMSで割った値。途中再生はtick 768から始め、ループはtick 3456から768へ1回戻した。どちらも次の変化点に達する前のCore Audio callbackの録音を比べた。範囲書き出しはtick 768〜3456で両製品とも84,000フレーム。HALion 7の対応区間との差は0.0032%。Sonic 7は主にBand切替後に0.554%の差が出た。音量を変えない対照でも0.555%、同じ指定で再書き出したときは0.0019%で、切替後の波形に試行間の差があった。Sonicの範囲WAVで、音量を変えたことによる波形差のRMSは91.3 LSB、全区間WAVの対応箇所では91.2 LSBだった。[比較処理と測定範囲](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-play.ih2fse7O/verify-release.py)

名前付き奏法を使う既存Projectを今回のReleaseで書き出し、両製品で変更前のWAVとバイト一致した。最終ReleaseのCTestは166件すべて通過した。スピーカー等の物理出力の録音・聴取は統合受入で扱う。[既存Projectの比較](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-play.ih2fse7O/baseline-comparison.log) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-play.ih2fse7O/ctest-final.log) · [Release候補と再現資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-note-expression-play.ih2fse7O/SHA256SUMS)
