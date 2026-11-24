# UIF-04-69 Toggle MIDIとMIDI機器の選択

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-66-output-hidden.jpg`、`opt-68-midi-toggle-state.jpg`（1280×752 px） | Transport Optionsの右側、Play Cursorと設定アイコンの間にオリーブ色の音符。オンは押し込まれ、左クリック後のオフは平らな枠。後者の青い光と矢印は操作ツールの表示。 |
| `opt-69-midi-options-open.jpg`（566×350 px） | MIDIオフでも右隣から設定画面が開く。左上のMIDI Inputと、その直下のEcho MIDI Input Deviceが別々のコンボ。どちらもNone。 |
| `opt-70-midi-input-list.jpg`、`opt-72-echo-input-list.jpg`（228×14 px） | どちらのドロップダウンも、青地に白い文字で選択中のNoneだけを表示。 |

原版の実機記録では入力機器の候補がNoneだけだった。同梱HelpはToggle MIDIを機器との接続の一時切替と説明する。Core MIDIでの信号確認はMac側の検証（L）。[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#toggle-midi-と-midiperformance-options) · [原版の音符ボタン](../../local/evidence/ui-fidelity/UIF-04-69/original-toggles.png) · [原版の設定と候補](../../local/evidence/ui-fidelity/UIF-04-69/original-options.jpg)

変更前の音符ボタンは入力未選択で無効になり、モニター設定を切り替えていた。MIDI/Performance Optionsの左列にはMIDI Output DeviceとInput Monitoringがあり、エコー入力のコンボがなかった。音符ボタンをToggle MIDIとして常時操作できるようにし、選択済みの機器を保持したままMIDIの入出力を一時停止する。停止時に外部出力と内蔵モニターの保持音を解除し、再開時に演奏中の外部出力へ状態を再送するようレンダラーに要求する。別起動時はオンから始める。[変更前](../../local/evidence/ui-fidelity/UIF-04-69/before-dialog.jpg) · [Macの押し込み表示](../../local/evidence/ui-fidelity/UIF-04-69/macos-toggles.png) · [機器制御](../../modules/engine/src/midi_devices.cpp)

設定画面に独立したEcho MIDI Input Deviceを追加した。保存済みの旧設定で録音入力にエコーが連動していた場合は **Same as MIDI Input** を表示する。別々の機器を選んだ場合、Echo MIDI Input Deviceからの入力は選択した内蔵モニター／Thruへ送り、録音にはMIDI Inputからの入力を使う。同じ機器を両方に指定した場合は共通の受信を使う。MacのInput Port、MIDI Output Device、Input Monitoringは既存の入出力設定を引き継いだ。[設定画面と保存](../../apps/desktop/src/appearance/TransportOptions.cpp)

| macOS 15.6.1のRelease | 確認結果 |
| --- | --- |
| 1280×828 pt、機器なし | Toggle MIDIはオンからオフに切り替わり、オフのまま設定を開けた。両入力欄のリストにNoneが1行。Escでリストを閉じ、Cancelで設定を閉じた。オフでも内蔵再生が進み、48 kHzのCore Audio callbackで発音を確認した。 |
| 900×828 pt、仮想Core MIDIの入力2本と出力 | 両リストに2つの入力を表示。別々の機器を仮選択してCancelすると、再表示時は両方ともNone。オフのまま3機器とSynth + Thruを確定した。送った2音のOn／Offは受信・送出とも0件。オンに戻すとRecord MIDIが有効になり、選択済みのエコー入力を内蔵出力と仮想MIDI出力で確認した。 |
| 録音と別起動 | MIDI Inputから送った音高84だけが録音に加わり、Echo MIDI Input Deviceから送った音高85は仮想MIDI出力へ届いた。保存した検証用Segmentで音高84・Velocity 100・Release 25を確認。オフで終了した後、別起動で3機器とSynth + Thruを復元し、Toggle MIDIはオンで始まった。 |

原版5枚と同じ入口、押し込み、機器なしの候補、選択の取消しを修正して受入。1280 ptと900 pt、仮想Core MIDIの信号と保存を照合した。Release CTest 145件、core ASan／UBSan 144件、別実行のCore MIDI probe 22段階が成功。原版で接続機器を使った挙動、物理MIDI、実音の録音・聴取は未検証。Echo MIDI Inのチェック、Output PChannelsのスピンとAdvancedはUIF-04-70で照合する。[NoneのみのMIDI Input](../../local/evidence/ui-fidelity/UIF-04-69/main-midi-list.jpg) · [NoneのみのEcho MIDI Input](../../local/evidence/ui-fidelity/UIF-04-69/main-echo-list.jpg) · [900 ptの機器確定前](../../local/evidence/ui-fidelity/UIF-04-69/narrow-commit-draft.jpg) · [別起動の設定](../../local/evidence/ui-fidelity/UIF-04-69/reopen-options.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-69/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-69/verification.json) · [Core MIDI probe](../../local/evidence/ui-fidelity/UIF-04-69/core-midi/report.json)
