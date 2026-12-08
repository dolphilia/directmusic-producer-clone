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
| 共有エフェクトの公開パラメーター | HALion 7またはSonic 7で **Assign to New Automation** を使い、ProducerでCC102〜119へ登録 |

Quick Controlsは、Programに用意された演奏用ノブです。HALion 7はProgram TreeとSound Editorから任意の対応パラメーターをQuick Controlへ割り当てられます。ノブに付いている名前と割り当てをエディターで確認し、他のMIDI設定で使っていない番号を使います。AUX 2〜4とQuick Controlsの標準割り当ては製品資料を参照します。[Quick Controlsの割り当て](https://www.steinberg.help/r/halion/7.5/en/halion/topics/global_functions_and_settings/quick_controls_assigning_t.html) · [HALionの工場MIDI割り当て表](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html)

## 共有Reverb MixをCC102で動かす

1. Producerを停止し、音源エディターで **AUX FX 1** のReverbを開きます。**Mix** を右クリックして **Assign to New Automation** を選びます。AutomationのGlobal一覧で **Reverb.Mix** を確認します。Sonic 7では **Effects** からAUX FXを開けます。工場GM ModeのMultiにはAUX FX 1にReverbが入っています。
2. **表示 → HALion ミキサー → HALion オートメーション…** を開きます。**Reverb.Mix** を検索して選び、PChannel 1、CC102を指定して **Apply** を押します。先にSequence Partを選んでおくと、同じ画面からCCレーンを追加できます。**アドイン → プラグイン音源…** の **Default** 行からも同じ画面を開けます。
3. PChannel 1のSequenceにCC102を追加します。AUXを比較するパートのCC91は127に固定し、CC102だけを0と127に変えます。別のパートのSendを0にすれば、その直接音を対照にできます。
4. ProjectとSegmentを保存し、別起動から全区間と切替直後の範囲をWAVにします。CC102の値は、PChannel 1から送っても、Reverbに送っている各パートの共有AUXに反映されます。パートごとの深さを変えるときは、それぞれのPChannelでCC91を送ります。[HALionのAutomation設定](https://www.steinberg.help/r/halion/7.5/en/halion/topics/automation/automation_setting_up_c.html) · [SonicのAutomation設定](https://www.steinberg.help/r/halion-sonic/7.5/en/halion/topics/automation/automation_setting_up_c.html) · [HALion 7のWAV照合](../../development/halion-mixer-2026-12-07.md#aux-sendとreverb-mix) · [Sonic 7のWAV照合](../../development/halion-expansion-sonic-automation-2026-12-08.md)

従来の入力欄を使う場合は、同じ画面から **Edit Routes as Text…** を開き、`1/102=Reverb.Mix` と入力します。複数の割り当ては **|** で区切ります。

DelayやEQのノブでも、**Assign to New Automation** で一意の名前を公開できる場合は、同じ手順で空いているCCを割り当てられます。エフェクトやProgramを入れ替えると、公開名やIDが変わる場合があります。曲の代表区間を再生して、必要なら古い割り当てを削除して保存し、新しい名前を登録します。[古い割り当ての復旧](troubleshooting.md)

## パラメーター専用レーンでノブの変化を描く

1. 対象のSegmentを開き、**HALion オートメーション…** で **Reverb.Mix** などの公開パラメーターとPChannelを選びます。**Add Parameter Lane** を押すと、Parameter Controlトラックに公開名のレーンが追加されます。
2. レーンのメニューから **Draw Curve** を選び、変化の開始と終了を指定します。既存カーブのプロパティから形状や値を編集できます。値は0〜1です。たとえばMixを半分にする場合は0.5を指定します。
3. SegmentとProjectを保存します。音源側でそのノブを公開した状態もProjectに保存してください。途中から再生・書き出しすると、その位置の値から始まります。SMFで同じ操作を渡すときは、上のCCレーンを使います。[両製品での専用レーン検証](../../development/halion-expansion-parameter-lanes-2026-12-08.md)

## HALionエディターのノブ操作を記録する

1. 対象のパラメーター専用レーンを右クリックし、**ノブの記録を待機（Arm Knob Recording）** を選びます。ステータスバーにSegment名、パラメーター名、PChannelが表示されます。
2. Segmentを再生し、開いたHALionエディターで選択したノブを動かします。**S1 Volume** を記録する場合、HALion 7ではSlot RackのSlot 1にある青い音量バー、Sonic 7ではSlot 1を選んで上部のオレンジ色の音量バーを使います。停止すると操作した位置のカーブがレーンに入ります。既存カーブと重なった場合は、表示された範囲を確認して置き換えを確定します。
3. 記録中のテイクを破棄するには、レーンのメニューから **ノブの記録を取り消す（Cancel Knob Recording）** を選びます。確定したテイクは1回のUndoで戻せます。再演奏するにはSegmentとProjectを保存します。[Slot音量の記録と再演奏](../../development/halion-expansion-knob-acceptance-2026-12-08.md)
