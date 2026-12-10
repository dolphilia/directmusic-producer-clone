# HALion Sonic 7の設定

## GM初期設定

1. [初期設定](setup.md) で **HALion Sonic 7 (VST3)** を選び、そのProjectでSonicのエディターを開きます。
2. **Options → Edit / MIDI → Program Changes → GM Mode** を選びます。確認ダイアログで進むと工場GM Multiが読み込まれます。すでにGM ModeにしたMultiがあれば、Producerの **プラグイン音源… → Default → Load Multi…** から読み込む方法もあります。
3. 停止中に **アドイン → プラグイン音源… → Default → GM Sound Names…** を選び、**Factory GM** と入力して **Apply** を押します。Producerに工場GMの128音色の名前が登録されます。
4. PChannel 1の **音色を選択 → HALion Programs…** から **[GM 001] Acoustic Grand Piano** を選びます。PChannel 10はGMキット用です。ピアノとドラムを試聴し、Projectを保存します。[SonicのGM画面と保存の照合](../../development/halion-sonic-gm-band-2026-12-07.md) · [両製品の統合検証](../../development/halion-integrated-release-2026-12-08.md)

![SonicのPChannel 1用ブラウザー。GMピアノを選択し、右下のChooseで確定する](assets/sonic-program-browser.png)

Producer Releaseの操作確認でのSonic 7.5.10のブラウザー。音色名、ライブラリ、分類を確認してから **Choose** を押します。[利用ガイドの検証](../../development/halion-guide-verification-2026-12-08.md)

## GM外の音色を使う

### インストール済みの工場Programを選ぶ

BandまたはSequenceの **HALion Programs…** → **All Libraries** でライブラリを選びます。たとえば **Carrier8** の **Altered Wave** や **Model C** の **All Bars** を検索し、**Audition** で試聴して **Choose** で確定できます。HALion 7を同じMacにインストールすると、Producerが必要なProgramをSonic用に準備します。Projectには工場音色の参照が保存されるので、移行先でも両製品と該当ライブラリを使えるようにします。

PChannel 10はGMキット用です。同じSegmentの同じPChannelで工場Programを使う場合は、各Bandの音色をそろえます。複数の工場Programを使う曲では、それぞれに別のPChannelを割り当てます。

### Sonic側でGM番号を付ける

1. 使いたい音色をSonicのMediaBayで探し、**GM Sound** 列で番号を割り当てます。工場コンテンツから編集するときは、必要に応じて別名でユーザーProgramを作ります。同じ番号が複数の音色に付いている場合はRatingで選択が変わるため、先に意図した音色が読み込まれることを確認します。
2. Producerの **GM Sound Names…** で、例えば **127=My Organ | 1=My Piano** と入力します。登録を編集する画面なので、他の番号も使うときは既存の行を保持します。
3. BandまたはSequenceの **HALion Programs…** を開き、登録した名前を検索します。**Library** 列に **GM 127** などの登録番号が表示されます。**Audition** で試聴し、**Choose** で確定します。MediaBayとProducerの表示番号は1〜128、MIDIの値は0〜127です。127を表示する音色はMIDI値126を使います。

Producerには名前と番号が保存されます。どのProgramがその番号で読み込まれるかは、別のMacでもSonicのMediaBayで確認します。MIDI ch 10はGMキット用です。同じ番号による旋律音色の切替対象はch 10以外です。[GM Sound番号の割り当て](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/managing_sounds/sounds_assigning_a_gm_program_change_number_t.html) · [対象パートと他パートのPCM比較](../../development/halion-sonic-gm-band-2026-12-07.md)

### Sonic用の単体Programを使う

Sonicで音色を単体Programとして保存し、Producerの **HALion Programs… → Open Preset File…** で選びます。PChannel 10以外で、同一Segmentの同一PChannelには共通の単体Programを使います。曲中で別の単体音色も使いたい場合は、それぞれ別のPChannelへ割り当てます。Projectと一緒に単体ファイルを保管してください。[Sonic単体Programの再演奏](../../development/halion-integrated-release-2026-12-08.md#halion-sonic-7)

## 再生前の音色準備

Projectを開くと、停止位置で使うGM音色、工場Program、単体Programを準備します。準備中に **再生** を押すと、必要な音色を待ってから演奏します。待機中の再生要求は **停止** で取り消せます。

次回の起動でも同じ位置から再生したい場合は、Projectを開いて演奏を始める前にその位置へ移動し、音色の準備が終わってから保存します。保存したMultiと音色の番号、登録名、配線、プラグインの版が合うと、読み込み済みの音色を再利用します。同じSlotを使う追加出力の試験では、第3小節から再生したときのPlayから初音までが約10.0秒から約4.1秒になりました。保存時と異なるGM音色から始める場合や、単体Programを更新した場合は、必要な音色を準備してから再生します。[途中開始の保存と別起動の比較](../../development/halion-expansion-sonic-prepared-split-2026-12-08.md)

SonicのエディターでMultiを入れ替えた後に再生すると、現在位置のBandが指定する音色を再準備します。エディターを開いたままでも再生できます。必要な音色が変わった場合の最初のPlayは読み込みを待ち、準備後のPlayでは結果を再利用します。[エディターでMultiを変更した試験](../../development/halion-expansion-sonic-editor-multi-2026-12-08.md)

演奏中のGM音色切替では、空きSlotがあれば次の音色を先読みします。切替前に押した音は元のSlotで鳴り続け、鍵盤やペダルを離したときに止まります。SonicのエディターやMulti書き出しは停止してから開きます。[空きSlotを使ったBand切替の検証](../../development/halion-expansion-sonic-band-switch-2026-12-08.md)

空きSlotを先読みする曲は、一時的な音色を入れる前のMultiを保存します。次回開いたときにGM音色の準備が入る場合があります。[空きSlotを使う曲の保存と再起動の計測](../../development/halion-expansion-sonic-prepared-split-2026-12-08.md#曲頭の待ち時間の追試)

16パートすべてを使う場合や明示的な追加出力を保つ場合は、Transportの状態表示に同じSlotを使う旨が出ます。Sequenceのノートで休符を確定できる曲では、Bandを切り替え、対象パートの鍵盤とサステインを解除してから次のノートまで**実際の再生速度で約6秒**空けると、その間にGM音色を準備できます。他のパートは演奏を続けられます。休符が短い場合は従来のGM切替になり、保存済みMultiによっては旧音色が残ります。[16パート使用時の条件と測定](../../development/halion-expansion-sonic-occupied-rest-2026-12-08.md)

## ミックスと内蔵エフェクト

SonicのMixerでSlotの音量・パンとSendを操作できます。工場MIDI割り当てではCC7／10／11とAUXのCC91〜94を使います。曲では対応するPChannelのレーンに値を入れ、GM ModeのMultiで演奏しながら確認します。

Producerの **HALion オートメーション…** では、たとえば **S1 Volume** を検索し、PChannel 1のCC102に登録できます。共有リバーブはSonicの **Effects → AUX FX 1 → Reverb** でMixを公開し、Producerで **Reverb.Mix** を選びます。送る量をパートごとに変える場合は、そのPChannelのCC91を使います。[共有リバーブの手順](effects.md#共有reverb-mixをcc102で動かす) · [音量と残響の実測](../../development/halion-expansion-sonic-automation-2026-12-08.md)

Sonicの **Learn CC** は、対応するノブを右クリックして選び、MIDIコントローラーを動かして番号を覚えさせます。割り当てた番号が右クリックメニューに出ることを確かめ、同じ番号をProducerのSequenceに入れます。割り当ての解除は **Forget CC** です。対応するノブと既存の割り当てはSonicの操作画面で確認します。工場マッピング以外のSonicの操作は製品仕様に基づきます。[MIDIコントローラーの割り当て](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/midi_editing_and_controllers/midi_controllers_assigning_t.html) · [Sonicの工場MIDI割り当て表](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html)
