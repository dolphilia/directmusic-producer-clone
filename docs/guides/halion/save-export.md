# 保存・移行・書き出し

## 編集を続けるために保存する

再生を停止して **ファイル → プロジェクトを保存** を選び、変更したSegmentも保存対象にします。Producerを閉じて別起動からProjectを開き、**Default** 行と第1小節、第3小節の音色を確認します。エディターでMixer、AUX、必要な公開オートメーションを確認し、同じ位置から再生します。

| 保存・移行するもの | 中身 |
| --- | --- |
| Projectの **.pro** | 標準音源、ラックの状態と配線、名前付きオートメーション、登録したSonic GM名、文書への参照 |
| Projectが参照するSegment等 | ノートとCC、BandのProgram参照、AudioPath、Waveなど曲の素材。外部参照はフォルダ構成ごと保持 |
| **Save Multi As…** で保存した **.vstpreset** | ラック全体を再利用するための控え。読み込んだ音色が必要とするサンプルは別途必要 |
| **Open Preset File…** で選んだ単体 **.vstpreset** | Project内のファイルは `.pro` からの相対パスで保存。Project外のファイルは選択した場所を参照 |
| Steinberg側のVST3・ライセンス・コンテンツ | 両方の環境で必要な製品とライブラリを有効にする。Sonicの独自GM番号とRatingも確認 |

同じ **.vstpreset** 拡張子でラック全体と単体Programが保存されます。ファイルの用途を名前で区別しておくと、移行後の再選択が容易になります。[音色の選び方](sounds.md) · [ライブラリ移動と登録](https://helpcenter.steinberg.de/hc/en-us/articles/14319516236690-Moving-VST-Sound-Content)

## 単体ProgramをProjectと一緒に移す

1. `.pro` のあるフォルダに **Presets** などのサブフォルダを作り、使用する単体 **.vstpreset** を置きます。
2. BandまたはSequenceの **HALion Programs… → Open Preset File…** から、そのフォルダに置いたファイルを選び直してProjectを保存します。SegmentやStyleを別のサブフォルダに保存していても、相対パスの起点は `.pro` の場所です。
3. フォルダ構成を保ったまま別の場所へ移します。Producerの **プロジェクトを複製** でも、Project内にある相対参照の単体Programを複製先にコピーできます。複製した `.pro` を開いて再生します。

以前に絶対パスで保存した単体Programは、保存済みの場所から読み込みます。持ち運ぶ場合は、手順2でProject内のファイルを割り当て直します。

## 欠落した音色を探して再リンクする

1. HALionを標準音源にしたProjectで **表示 → HALion 音色参照…** を開きます。文書、Band、PChannelごとに参照を確認できます。工場音色はMediaBayの索引結果、SonicのGM音色は番号と登録名も表示します。
2. **Search Folder…** で音色を探すフォルダを指定します。サブフォルダも検索し、同名の互換Programを候補に出します。ファイル名を変えた場合は、行を選んで **Choose File…** から指定します。
3. 行ごとに **Replacement file** で候補のパスを確認して選びます。同名の候補が複数ある場合はフォルダ名も確認します。選んだ行には **Relink queued** が表示され、**Keep current reference** に戻すとその行の変更を取り消せます。
4. **Apply Relinks** で選んだ参照を一括更新し、Projectを保存します。ダイアログで **Cancel** を選ぶと保留中の指定を破棄します。適用後は各文書の **元に戻す** でその文書の音色参照を戻せます。[Sonic 7での選択、取消し、別起動の検証](../../development/halion-expansion-project-switch-relink-2026-12-08.md#sonic-7の参照点検から再リンクする)

工場音色で **Missing factory Program or library** が表示される場合は、対象ライブラリの登録とMediaBayの索引を確認してください。Sonicで **GM name not registered** が表示される場合は、ProjectのGM音色名とHALion内のProgram番号を照合します。[SonicのGM設定](sonic.md) · [ライブラリ移動と登録](https://helpcenter.steinberg.de/hc/en-us/articles/14319516236690-Moving-VST-Sound-Content)

## 全区間と範囲をWAVにする

1. 書き出すSegmentを選び、**ファイル → オーディオを書き出し…**（Export Audio…）を開きます。**Start (ticks)** を0、**End (exclusive ticks)** をSegmentの終端にします。例の4小節では12288です。**Choose File…** からWAVを保存します。
2. 同じSegmentで **Start (ticks)** を6144にすると、第3小節頭から書き出せます。別のファイルに保存し、曲頭から通したWAVの第3小節とProgram、音量、パン、Send、エフェクトの変化を比較します。
3. 途中範囲は、先行する演奏やコントローラーを再現するために処理時間がかかる場合があります。SonicのGM変更やAスロットの再利用がある曲は、切替を進めるために実時間に合わせて処理する場合があります。ゆらぎのある音色は、音高と発音位置、左右バランス、残響を照合します。[16パートと範囲WAVの比較](../../development/halion-integrated-release-2026-12-08.md)

HALionの出力は、Producerで処理したDLS、SoundFont、Waveの出力などとステレオミックスに合流します。HALion自体のInsertやAUX、Masterを調整すると、そのHALionの音に反映されます。ProducerのAudioPathでDLSやWaveを加工している混在曲では、HALionからのステレオ出力は別経路で合流します。[ライブの出力経路](../../../modules/engine/src/audio_player.cpp) · [WAVの出力経路](../../../apps/desktop/src/playback/AudioExport.cpp)

    Sequence・Band → 標準HALion → Slot Insert・AUX → HALionのステレオ出力 ┐
    DLS・SoundFont・Wave → Producerのミックス・AudioPath ─────────────┼→ ミックスWAV
    個別割り当ての別プラグイン → プラグインの出力 ────────────────────┘

## HALionのバスごとにWAVを作る

1. HALionエディターで各Slotの出力を決めます。HALion 7のメインはProducerで **Master**、Sonic 7のメインは **HS Main** と表示されます。Sonic 7ではエディターのSlotで **Out 2** を選ぶと、Producerの **HS Out 2** に届きます。この配線はMultiに保存されます。[HALionのSlot出力](https://www.steinberg.help/r/halion/7.5/en/halion/topics/managing_sounds/slot_controls_r.html) · [Sonicのルーティング](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/mixing/hs_routing_c.html)
2. Producerの **表示 → HALion ミキサー → オーディオ出力…** を開きます。ミックスで聴きたいバスは **再生**、個別ファイルに欲しいバスは **WAV** を選びます。表示名に「ドラム」などを入れて適用し、Projectを保存します。
3. **オーディオを書き出し…** の **Outputs** で **Mix and HALion buses** を選び、範囲と新しいWAV名を指定します。たとえば `曲.wav` と同じフォルダに `曲 - 2 ドラム.wav` ができます。すべて同じ演奏から作られ、開始位置と長さは揃います。ファイル名が重なる場合は、新しい基準名を選びます。[MainとOut 2の比較結果](../../development/halion-expansion-output-buses-2026-12-08.md)

HALion 7の共有リバーブを分けるには、HALionの **Mixer → AUX** でリバーブを挿したAUXの出力を **Out 3** などに切り替え、Producer側でもそのバスを **WAV** の対象にします。[HALionのAUX出力設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/mixing/output_assignment_of_an_aux_bus_changing_t.html)

HALion 7では、同じProgramのLayerやZoneを別々のWAVにできます。Layerのバスは **Mixer** で **Show Depending Bus Channels** を有効にし、Program TreeでLayerを選んで出力先を指定します。ZoneはProgram Treeで選び、**Sound** または **Zone** エディターの **Amplifier → Output** でプラグイン出力を指定します。たとえばSlotを **Master**、Layerを **Out 2**、Layer内の特定のZoneを **Out 3** にすると、Out 3へ直結したZoneはLayerとSlotのバスを経由しません。Producerの **オーディオ出力…** では、使った出力先を再生やWAVの対象にします。[Layerのバス設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/mixing/output_assignment_of_an_audio_bus_changing_t.html) · [Zoneの出力設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/editing_zones/sound_editor_amplifier_section_r.html) · [実機での出力照合](../../development/halion-expansion-zone-outputs-2026-12-08.md)

現在のローダーを含むHALion 7のMultiでは、Band切り替え用に割り当てられたB Slotが、対応するA Slotの出力先を引き継ぎます。たとえばA1を **Out 4** にすると、切り替え前の保持音と切り替え後の発音を同じWAVに収録できます。以前のローダーを含むMultiでは保存済みの配線を使います。ステータス欄に出力確認の案内が出たら、そこに表示されたA SlotとB Slotの出力先をHALionエディターで確認してください。[ポートBの出力継承の照合](../../development/halion-expansion-output-buses-2026-12-08.md#動的に割り当てたb-slotの出力継承)

## MIDIファイルで受け渡す

**ファイル → MIDIファイルを書き出し…**（Export MIDI File…）はノートやMIDIで表現できるProgram Change、CCを渡す用途に使います。相手の環境では音源とProgram番号の対応を確認します。HALionのMediaBay参照、Multi、エフェクト、CC102を公開パラメーターへ割り当てる設定はProducer Projectと音源側にあります。音の完成形を渡すときはWAVを使います。
