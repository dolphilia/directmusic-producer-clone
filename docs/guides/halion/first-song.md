# 最初の1曲

4小節のSegmentでピアノとドラムを鳴らします。音源を [初期設定](setup.md) で選びます。Sonic 7の場合は [SonicのGM初期設定](sonic.md) を終えてから進みます。

## 1. Segmentと演奏パートを作る

1. **ファイル → 新規プロジェクト…**（New Project…）からProjectを作ります。**ファイル → 新規ファイル…**（New Files…）で **Segment** を追加し、Lengthで4小節にします。初期の拍子は4/4、テンポは120 BPMです。
2. トラック追加で **シーケンス**（Sequence）と **音色セット**（Band）を追加します。音色セット行の第1小節頭を右クリックし、**挿入**（Insert）を選びます。開いたBandの一覧で **PChannelを追加・削除**（Add/Remove PChannels）から1と10を追加します。[Segment作成とトラック追加](../../development/reconstruction-gui-segment-creation-2026-11-11.md) · [BandのPChannel操作](../../development/reconstruction-gui-band-editor-2026-11-12.md)
3. シーケンスにPChannel 1とPChannel 10のパートが表示されるようにします。必要ならシーケンスのヘッダーから **シーケンス パートを追加…**（Add Sequence Part…）を選びます。
4. Bandの楽器選択でPChannel 1に **[GM 001] Acoustic Grand Piano**、PChannel 10に **[GM 129] Stereo GM Kit** を設定します。SonicではGM ModeにしてPChannel 10のブラウザーを開くと、キットを選べます。[音色の選び方](sounds.md)

**PChannel** はProducer内でノートやコントローラーを送るための番号です。標準HALionにつないだPChannel 1〜16は、基本状態でHALionのポートAのMIDI ch 1〜16に対応します。**Slot** はHALion内で1つの音色を受け持つ場所です。

| Producer | 標準HALionでの受け口 |
| --- | --- |
| PChannel 1 | ポートA ch 1。例ではピアノ |
| PChannel 2〜9、11〜16 | ポートAの同じ番号のチャンネル |
| PChannel 10 | ポートA ch 10。例ではGMドラム |
| PChannel 17以降 | 既定HALionの16パートの外。必要な音源を個別に割り当てる |

明示的にDLSや別プラグインへ割り当てたパートは、その音源を通ります。HALion 7の演奏中の差替えでは、Producerが準備済みのポートBのSlotに送る場合があります。[編曲と再生](arrange.md) · [共有ラックの構成](../../decisions/0011-halion-default-instrument.md)

## 2. 音符を入力して再生する

Sequenceのピアノロールを展開し、下表の音符を入力します。位置は「小節.拍」です。数値はMIDIノート番号です。高さの表記が環境で異なる場合は番号を基準にします。ピアノは約1拍、ドラムは約4分の1拍で入力します。

| 位置 | PChannel 1のピアノ | PChannel 10のドラム |
| --- | --- | --- |
| 1.1 | 60 | 36 |
| 1.2 | 64 | 38 |
| 1.3 | 67 | 36 |
| 1.4 | 72 | 38 |
| 2.1 | 67 | 36 |
| 2.2 | 64 | 38 |
| 3.1 | 60 | 36 |
| 3.2 | 64 | 38 |
| 3.3 | 67 | 36 |
| 3.4 | 72 | 38 |
| 4.1 | 60 | 36 |

Sequenceの鍵盤で各パートを試聴してから、再生ツールバーのPlayを押します。曲頭からピアノが鳴り、低いノート36がキック、38がスネアとして聞こえます。2小節目の後半の空きは、後で音色を切り替えるために使えます。

## 3. 保存して別起動からWAVにする

1. **ファイル → プロジェクトを保存**（Save Project）で保存します。
2. Producerを閉じて、保存したProjectを開き直します。エディターまたは **Default** 行で標準音源とPChannelを確認し、同じSegmentを再生します。
3. Segmentを表示した状態で **ファイル → オーディオを書き出し…**（Export Audio…）を選びます。開始を0、終了を12288 tickにして **Choose File…** からWAVを保存し、ピアノとドラムを確かめます。[保存・移行・書き出し](save-export.md)

次にPChannel 2を足します。HALion 7なら **All Bars** を検索し、ライブラリが **Model C** のProgramを選びます。Sonicでは手元の単体Programを用意するか、GM番号に登録した音色を選びます。PChannel 2にMIDIノート55を1.1と3.1に置くと、ピアノとドラムを保ちながらオルガンの音を比べられます。[音色の選び方](sounds.md) · [SonicでGM外を使う](sonic.md)
