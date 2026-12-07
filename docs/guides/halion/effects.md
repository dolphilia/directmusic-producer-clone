# 内蔵エフェクト

## InsertとAUXの使い分け

HALionのエディターを開いてMixerを表示します。1パートの音色全体にEQやコンプレッサーをかけるときは、そのSlotの **Insert** に入れます。複数パートで同じリバーブを使うときは共有の **AUX FX** に入れます。**AUX Send** は、Slotから共有エフェクトへ送る信号の量です。[HALionのInsertスロット](https://www.steinberg.help/r/halion/7.5/en/halion/topics/mixing/insert_effect_slots_using_c.html) · [MIDIとAUX FX](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/midi_controllers_and_aux_fx_c.html)

    PChannel 1 → Slot A1 → 直接音 ───────────────────→ HALion Master
                        └→ Send 1 ┐                   ↑
                                  ├→ AUX FX 1 Reverb ─┤
    PChannel 2 → Slot A2 → Send 1 ┘                   │
                        └→ 直接音 ───────────────────┘

## パートごとのリバーブをCC91で調整する

1. HALion 7のMixerで **AUX FX 1** に **Reverb** を挿します。Slot A1とA2それぞれのInsertから **Send → AUX FX 1** を追加します。
2. 共有ReverbのMixを固定します。PChannel 1と2に短い音を離して置き、PChannel 2のSendは0にします。
3. ProducerでPChannel 1にCC91レーンを追加します。Send 0と127の2回を同じ範囲から書き出して、ノート終了直後を比べます。PChannel 1の残響が変化し、Send 0のPChannel 2は比較用に使えます。[CCレーンの作り方](mix.md#sequenceでccの変化を描く) · [パート別Sendの対照WAV](../../development/halion-mixer-2026-12-07.md#aux-sendとreverb-mix)

| 変えたい値 | 操作 |
| --- | --- |
| SlotからAUX FX 1〜4に送る量 | 対応するSendを用意し、CC91／92／93／94 |
| ProgramのCutoffなど | Programに割り当て済みのQuick Control。工場マッピングのQC 1〜8は順にCC74／71／73／72／75／76／77／78 |
| Slotやエフェクトの任意のノブ | 音源側で **Learn CC** が出るノブを使い、受け取ったCCを割り当てる |
| 共有エフェクトの公開パラメーター | HALion 7で **Assign to New Automation** を使い、ProducerでCC102〜119へ登録 |

Quick Controlsは、Programに用意された演奏用ノブです。HALion 7はProgram TreeとSound Editorから任意の対応パラメーターをQuick Controlへ割り当てられます。ノブに付いている名前と割り当てをエディターで確認し、他のMIDI設定で使っていない番号を使います。AUX 2〜4とQuick Controlsの標準割り当ては製品資料を参照します。[Quick Controlsの割り当て](https://www.steinberg.help/r/halion/7.5/en/halion/topics/global_functions_and_settings/quick_controls_assigning_t.html) · [HALionの工場MIDI割り当て表](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html)

## HALion 7の共有Reverb MixをCC102で動かす

1. Producerを停止し、HALion 7の **AUX FX 1** のReverbを開きます。**Mix** を右クリックして **Assign to New Automation** を選びます。HALionのAutomation一覧に出る名前を確認します。例では **Reverb.Mix** です。
2. Producerで **アドイン → プラグイン音源…** を開き、**Default** 行を選びます。**HALion Automation…** を押し、**1/102=Reverb.Mix** と入力して **Apply** を押します。複数の割り当ては **|** で区切れます。パラメーター名は公開一覧の名前と一致させ、重複しない名前にします。
3. PChannel 1のSequenceにCC102を追加します。AUXを比較するパートのCC91は127に固定し、CC102だけを0と127に変えます。別のパートのSendを0にすれば、その直接音を対照にできます。
4. Projectを保存し、別起動から全区間と切替直後の範囲をWAVにします。CC102の値は、PChannel 1から送っても、Reverbに送っている各パートの共有AUXに反映されます。パートごとの深さを変えるときは、それぞれのPChannelでCC91を送ります。[HALionのAutomation設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/automation/automation_setting_up_c.html) · [Reverb Mixの対照WAV](../../development/halion-mixer-2026-12-07.md#aux-sendとreverb-mix)

DelayやEQのノブでも、**Assign to New Automation** で一意の名前を公開できる場合は、同じ手順で空いているCCを割り当てられます。エフェクトやProgramを入れ替えると、公開名やIDが変わる場合があります。曲の代表区間を再生して、必要なら古い割り当てを削除して保存し、新しい名前を登録します。[古い割り当ての復旧](troubleshooting.md)
